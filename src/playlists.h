// Ultimas playlists: le a biblioteca e aperta os botoes da propria janela do Spotify
// (acessibilidade do Windows, como um leitor de tela). Sem login e sem API.
// Os nomes dos botoes, por idioma, estao em idiomas.h.
#pragma once

struct Lista { std::wstring nome, botao; };
struct Resposta { bool ok; std::vector<Lista> listas; std::wstring tocou; };
struct Botao { std::wstring nome; com_ptr<IUIAutomationElement> el; };

static std::vector<Lista> listas;
static bool listasValidas, quererInteligente = true, quererMix = true;
static POINT menuEm;

static bool Termina(std::wstring const& s, std::wstring const& f) { return s.size() >= f.size() && s.compare(s.size() - f.size(), f.size(), f) == 0; }

static HWND AcharJanela()
{
    HWND a = nullptr;
    EnumWindows([](HWND h, LPARAM l) -> BOOL { if (!EhJanelaSpotify(h)) return TRUE; *(HWND*)l = h; return FALSE; }, (LPARAM)&a);
    return a;
}

// Deixa a janela legivel sem roubar o foco: atras de todas as outras. Ao final volta a minimizar.
struct JanelaAberta
{
    HWND h = nullptr, antes = nullptr; bool eraMin = false;
    com_ptr<IAccessible> acesso; // enquanto existir, o Spotify mantem a pagina acessivel
    com_ptr<IUIAutomation> ui = winrt::create_instance<IUIAutomation>(CLSID_CUIAutomation);
    com_ptr<IUIAutomationCondition> cond;
    com_ptr<IUIAutomationCacheRequest> cache;

    JanelaAberta()
    {
        h = AcharJanela();
        if (!h)
        {
            ShellExecuteW(nullptr, nullptr, APP, nullptr, nullptr, SW_SHOWNOACTIVATE);
            for (int i = 0; i < 60 && !h; i++) { Sleep(300); h = AcharJanela(); }
            if (!h) return;
        }
        eraMin = IsIconic(h);
        if (eraMin)
        {
            antes = GetForegroundWindow();
            Fundo();
            ShowWindow(h, SW_SHOWNOACTIVATE);
            Fundo();
        }
        com_ptr<IUIAutomationCondition> a, b;
        VARIANT v; v.vt = VT_I4;
        v.lVal = UIA_ButtonControlTypeId; ui->CreatePropertyCondition(UIA_ControlTypePropertyId, v, a.put());
        v.lVal = UIA_CheckBoxControlTypeId; ui->CreatePropertyCondition(UIA_ControlTypePropertyId, v, b.put());
        ui->CreateOrCondition(a.get(), b.get(), cond.put());
        ui->CreateCacheRequest(cache.put());
        cache->AddProperty(UIA_NamePropertyId);
    }
    ~JanelaAberta() { if (h && eraMin) { DevolverFoco(); ShowWindow(h, SW_SHOWMINNOACTIVE); } }

    void Fundo() { SetWindowPos(h, HWND_BOTTOM, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE); }
    // o Spotify se ativa sozinho quando um botao dele e apertado
    void DevolverFoco()
    {
        if (!eraMin || GetForegroundWindow() != h) return;
        if (antes && antes != h && IsWindow(antes) && !IsIconic(antes)) TrazerParaFrente(antes);
        Fundo();
    }

    std::vector<Botao> Botoes()
    {
        std::vector<Botao> r;
        if (!acesso)
        {
            HWND pagina = nullptr;
            EnumChildWindows(h, [](HWND f, LPARAM l) -> BOOL
            {
                wchar_t c[64] = L""; GetClassNameW(f, c, 64);
                if (wcscmp(c, L"Chrome_RenderWidgetHostHWND")) return TRUE;
                *(HWND*)l = f; return FALSE;
            }, (LPARAM)&pagina);
            if (pagina) AccessibleObjectFromWindow(pagina, (DWORD)OBJID_CLIENT, __uuidof(IAccessible), acesso.put_void());
        }
        com_ptr<IUIAutomationElement> raiz; com_ptr<IUIAutomationElementArray> v;
        int n = 0;
        if (FAILED(ui->ElementFromHandle(h, raiz.put())) || FAILED(raiz->FindAllBuildCache(TreeScope_Descendants, cond.get(), cache.get(), v.put())) || !v) return r;
        v->get_Length(&n);
        r.reserve(n);
        for (int i = 0; i < n; i++)
        {
            Botao b; BSTR s = nullptr;
            if (FAILED(v->GetElement(i, b.el.put())) || FAILED(b.el->get_CachedName(&s)) || !s) continue;
            b.nome = Normal(s); SysFreeString(s);
            r.push_back(std::move(b));
        }
        return r;
    }

    // procura ate achar (o ultimo que serve e o da pagina; o da barra de baixo vem antes)
    template <class F> Botao Esperar(F serve, int ms)
    {
        for (ULONGLONG fim = GetTickCount64() + ms;;)
        {
            DevolverFoco();
            Botao a;
            for (auto& b : Botoes()) if (serve(b.nome)) a = b;
            if (a.el || GetTickCount64() > fim) return a;
            Sleep(200);
        }
    }
};

static void Apertar(JanelaAberta& j, Botao const& b)
{
    com_ptr<IUIAutomationInvokePattern> i; com_ptr<IUIAutomationTogglePattern> t;
    if (SUCCEEDED(b.el->GetCurrentPatternAs(UIA_InvokePatternId, IID_PPV_ARGS(i.put()))) && i) i->Invoke();
    else if (SUCCEEDED(b.el->GetCurrentPatternAs(UIA_TogglePatternId, IID_PPV_ARGS(t.put()))) && t) t->Toggle();
    // o Spotify vem para a frente logo depois do clique; devolve o foco na hora
    for (int i = 0; i < 25 && j.eraMin; i++) { if (GetForegroundWindow() == j.h) { j.DevolverFoco(); break; } Sleep(10); }
}

static bool Desligado(Botao const& b)
{
    com_ptr<IUIAutomationTogglePattern> t; ToggleState e = ToggleState_On;
    return SUCCEEDED(b.el->GetCurrentPatternAs(UIA_TogglePatternId, IID_PPV_ARGS(t.put()))) && t && SUCCEEDED(t->get_CurrentToggleState(&e)) && e == ToggleState_Off;
}

// "Nome Playlist . Autor": devolve onde acaba o nome
static size_t FimDoNome(std::wstring const& n)
{
    for (int i = 0; i < IDIOMAS; i++)
    {
        size_t p = n.find(L" " + std::wstring(SPOTIFY[S_TIPO][i]) + L" \u2022 ");
        if (p != std::wstring::npos) return p;
    }
    return std::wstring::npos;
}
static bool Fixada(std::wstring const& n)
{
    for (int i = 0; i < IDIOMAS; i++) if (Termina(n, L" " + std::wstring(SPOTIFY[S_FIXADO][i]))) return true;
    return false;
}

static void LerListas(Resposta& r)
{
    JanelaAberta j;
    if (!j.h) return;
    // o Spotify monta a pagina aos poucos: so vale quando duas leituras seguidas forem iguais
    std::vector<Lista> anterior;
    for (ULONGLONG fim = GetTickCount64() + 12000; GetTickCount64() < fim; Sleep(150))
    {
        std::vector<Lista> agora;
        for (auto& b : j.Botoes())
        {
            size_t p = FimDoNome(b.nome);
            if (p == std::wstring::npos) continue;
            std::wstring n = b.nome.substr(0, p);
            if (Fixada(n)) continue; // as fixadas ficam sempre no topo, nao sao "recentes"
            agora.push_back({ n, b.nome });
            if (agora.size() == 5) break;
        }
        if (!agora.empty() && agora.size() == anterior.size()
            && std::equal(agora.begin(), agora.end(), anterior.begin(), [](auto& a, auto& b) { return a.botao == b.botao; }))
        {
            r.listas = std::move(agora);
            break;
        }
        anterior = std::move(agora);
    }
    r.ok = !r.listas.empty();
}

static void TocarLista(Resposta& r, Lista const& l, bool inteligente, bool mix)
{
    JanelaAberta j;
    if (!j.h) return;
    auto item = j.Esperar([&](auto& n) { return n == l.botao; }, 12000);
    if (!item.el) return;
    Apertar(j, item);
    // o idioma do Spotify pode ser diferente do idioma do Windows: vale o que tiver mais botoes reconhecidos
    int id = idioma, melhor = 0;
    for (ULONGLONG fim = GetTickCount64() + 8000; !melhor && GetTickCount64() < fim; Sleep(200))
    {
        auto todos = j.Botoes();
        for (int v = 0; v < IDIOMAS; v++)
        {
            int i = (idioma + v) % IDIOMAS, n = 0;
            for (int s = S_TOCAR; s <= S_DESATIVAR_INT; s++)
            {
                std::wstring nome = NomeBotao(s, i, l.nome);
                for (auto& b : todos) if (b.nome == nome) { n++; break; }
            }
            if (n > melhor) { melhor = n; id = i; }
        }
        // a barra de baixo tambem cita a playlist que ja toca; so vale com o botao de tocar da pagina
        bool pagina = false;
        for (auto& b : todos) if (b.nome == NomeBotao(S_TOCAR, id, l.nome) || b.nome == NomeBotao(S_PAUSAR, id, l.nome)) pagina = true;
        if (!pagina) melhor = 0;
    }
    if (!melhor) return;
    std::wstring s[S_TOTAL];
    for (int i = 0; i < S_TOTAL; i++) s[i] = NomeBotao(i, id, l.nome);
    std::wstring const &tocar = s[S_TOCAR], &pausar = s[S_PAUSAR];

    // o botao alterna: desligada > aleatoria > inteligente. Aperta ate nao haver mais o que ativar.
    auto ordem = [&](auto& n) { return n == s[S_ATIVAR] || n == s[S_ATIVAR_INT] || n == s[S_DESATIVAR] || n == s[S_DESATIVAR_INT]; };
    if (inteligente) for (int i = 0; i < 2; i++)
    {
        auto b = j.Esperar(ordem, 1500);
        if (!b.el || (b.nome != s[S_ATIVAR] && b.nome != s[S_ATIVAR_INT])) break;
        std::wstring antes = b.nome;
        Apertar(j, b);
        j.Esperar([&](auto& n) { return ordem(n) && n != antes; }, 2500);
    }
    auto ligarMix = [&](int ms)
    {
        auto b = j.Esperar([&](auto& n) { return n == s[S_MIX]; }, ms);
        if (b.el && Desligado(b)) Apertar(j, b);
        return (bool)b.el;
    };
    bool feito = !mix || ligarMix(1500); // sem Premium o botao nao existe e a playlist toca normal
    auto t = j.Esperar([&](auto& n) { return n == tocar || n == pausar; }, 1500);
    if (!t.el) return;
    if (t.nome == tocar) { Apertar(j, t); r.ok = (bool)j.Esperar([&](auto& n) { return n == pausar; }, 5000).el; }
    else r.ok = true;
    if (!feito) ligarMix(1500);
    r.tocou = l.nome;
}

static winrt::fire_and_forget Automatizar(HWND h, Lista l, bool inteligente, bool mix)
{
    co_await winrt::resume_background();
    auto r = std::make_unique<Resposta>();
    r->ok = false;
    try { if (l.nome.empty()) LerListas(*r); else TocarLista(*r, l, inteligente, mix); }
    catch (...) { r->ok = false; }
    if (PostMessageW(h, WM_LISTAS, 0, (LPARAM)r.get())) r.release();
}
