// Batuque - mini-player do Spotify ao lado do clima, na barra de tarefas do Windows 11.
// Versao nativa (C++). Para recompilar: build.cmd
#include <unknwn.h>
#include <windows.h>
#include <windowsx.h>
#include <commctrl.h>
#include <shellapi.h>
#include <shobjidl.h>
#include <shcore.h>
#include <uxtheme.h>
#include <wincodec.h>
#include <mmdeviceapi.h>
#include <audiopolicy.h>
#include <uiautomation.h>
#include <oleacc.h>
#include <winrt/Windows.Foundation.h>
#include <winrt/Windows.Foundation.Collections.h>
#include <winrt/Windows.Media.Control.h>
#include <winrt/Windows.Storage.Streams.h>
#include <algorithm>
#include <cmath>
#include <string>
#include <vector>

#include "idiomas.h"

#pragma comment(linker, "\"/manifestdependency:type='win32' name='Microsoft.Windows.Common-Controls' version='6.0.0.0' processorArchitecture='*' publicKeyToken='6595b64144ccf1df' language='*'\"")

using winrt::com_ptr;
namespace mc = winrt::Windows::Media::Control;

static const wchar_t* APP = L"spotify:";
static const wchar_t* RUN = L"Software\\Microsoft\\Windows\\CurrentVersion\\Run";
static const int LARGURA = 410, MINIMA = 260;

enum { WM_GERENTE = WM_APP + 1, WM_SESSOES, WM_MUSICA, WM_ESTADO, WM_DADOS, WM_VOLUME, WM_AUDIO, WM_CLIMA, WM_BARRA, WM_LISTAS };
enum { T_VIGIA = 1, T_BUSCAR, T_CAPA, T_ABRIR, T_COR, T_TENTAR, T_BOTAO, T_AVISO };
enum Zona { Z_NADA = -1, Z_ABRIR, Z_VOLTAR, Z_PLAY, Z_PASSAR, Z_MENOS, Z_MAIS, Z_LISTAS, Z_TOTAL };

struct Dados { unsigned vez; std::wstring titulo, artista, album; std::vector<BYTE> capa; int lado = 0; };

static HWND eu, dica;
static mc::GlobalSystemMediaTransportControlsSessionManager gerente{ nullptr };
static mc::GlobalSystemMediaTransportControlsSession sessao{ nullptr };
static mc::GlobalSystemMediaTransportControlsSessionManager::SessionsChanged_revoker revSessoes;
static mc::GlobalSystemMediaTransportControlsSession::MediaPropertiesChanged_revoker revMusica;
static mc::GlobalSystemMediaTransportControlsSession::PlaybackInfoChanged_revoker revEstado;
static unsigned vez;
static std::wstring titulo = L"Spotify", artista, textoDica, aviso;
static std::vector<BYTE> capa;
static int capaLado;
static bool automatizando, tocando, menuAberto, mouseDentro, sumir = true, cobrirClima;
static float volume = -1;
static int sobre = Z_NADA, apertado = Z_NADA, dpi = 96, climaDireita = 0, rodaResto, voltas;
static COLORREF fundo = RGB(28, 28, 28);
static HFONT fTitulo, fTexto, fIcone;
static HWND janelaSp, removido;
static com_ptr<ITaskbarList> lista;
static ULONGLONG maximizarAte;
static UINT msgBarraCriada;

static int E(int v) { return MulDiv(v, dpi, 96); }

// ---------- ajudantes de processo e janela ----------

static bool EhSpotify(DWORD pid)
{
    HANDLE p = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pid);
    if (!p) return false;
    wchar_t c[MAX_PATH]; DWORD n = MAX_PATH;
    bool ok = QueryFullProcessImageNameW(p, 0, c, &n);
    CloseHandle(p);
    if (!ok) return false;
    const wchar_t* b = wcsrchr(c, L'\\');
    return b && _wcsicmp(b + 1, L"Spotify.exe") == 0;
}

static bool EhJanelaSpotify(HWND h)
{
    wchar_t c[32];
    if (!IsWindowVisible(h) || !GetClassNameW(h, c, 32) || wcsncmp(c, L"Chrome_WidgetWin", 16) || !GetWindowTextLengthW(h)) return false;
    DWORD pid = 0;
    GetWindowThreadProcessId(h, &pid);
    return EhSpotify(pid);
}

static HWND JanelaSpotify()
{
    if (janelaSp && IsWindow(janelaSp) && IsWindowVisible(janelaSp)) return janelaSp;
    janelaSp = nullptr;
    EnumWindows([](HWND h, LPARAM) -> BOOL { if (!EhJanelaSpotify(h)) return TRUE; janelaSp = h; return FALSE; }, 0);
    return janelaSp;
}

// ---------- botao do Spotify na barra ----------

static void DevolverBotao()
{
    if (removido && lista && IsWindow(removido)) lista->AddTab(removido);
    removido = nullptr;
}

static void CuidarDoBotao()
{
    if (automatizando) return;
    HWND j = JanelaSpotify();
    if (j && sumir && IsIconic(j)) { if (lista) lista->DeleteTab(j); removido = j; }
    else DevolverBotao();
}

static void AbrirSpotify()
{
    maximizarAte = GetTickCount64() + 15000;
    ShellExecuteW(nullptr, nullptr, APP, nullptr, nullptr, SW_SHOWMAXIMIZED);
    SetTimer(eu, T_ABRIR, 400, nullptr);
}

// O Windows costuma negar a troca de janela ativa; ligar as entradas por um instante libera.
static void TrazerParaFrente(HWND j)
{
    HWND f = GetForegroundWindow();
    DWORD meu = GetCurrentThreadId(), ativo = GetWindowThreadProcessId(f, nullptr);
    bool ligado = ativo && ativo != meu && AttachThreadInput(meu, ativo, TRUE);
    BringWindowToTop(j);
    SetForegroundWindow(j);
    if (ligado) AttachThreadInput(meu, ativo, FALSE);
}

static void AlternarSpotify()
{
    HWND j = JanelaSpotify();
    if (!j) { AbrirSpotify(); return; }
    if (GetForegroundWindow() == j && !IsIconic(j)) { ShowWindowAsync(j, SW_MINIMIZE); return; }
    DevolverBotao();
    ShowWindowAsync(j, SW_SHOWMAXIMIZED);
    TrazerParaFrente(j);
}

// ---------- posicao ----------

static bool TelaCheia(HWND barra)
{
    HWND f = GetForegroundWindow();
    if (!f || f == eu) return false;
    wchar_t c[64] = L"";
    GetClassNameW(f, c, 64);
    for (auto n : { L"Progman", L"WorkerW", L"Shell_TrayWnd", L"Windows.UI.Core.CoreWindow", L"XamlExplorerHostIslandWindow" })
        if (!wcscmp(c, n)) return false;
    RECT r; MONITORINFO m{ sizeof m };
    if (!GetWindowRect(f, &r) || !GetMonitorInfoW(MonitorFromWindow(barra, MONITOR_DEFAULTTOPRIMARY), &m)) return false;
    return r.left <= m.rcMonitor.left && r.top <= m.rcMonitor.top && r.right >= m.rcMonitor.right && r.bottom >= m.rcMonitor.bottom;
}

static bool ClimaLigado()
{
    DWORD v = 1, n = sizeof v;
    RegGetValueW(HKEY_CURRENT_USER, L"Software\\Microsoft\\Windows\\CurrentVersion\\Explorer\\Advanced", L"TaskbarDa", RRF_RT_REG_DWORD, nullptr, &v, &n);
    return v != 0;
}

static RECT RectZona(int z)
{
    RECT r; GetClientRect(eu, &r);
    static const int larg[] = { 32, 32, 32, 28, 28, 30 };
    int x = r.right - E(4);
    RECT q{ 0, E(3), 0, r.bottom - E(4) };
    for (int i = Z_LISTAS; i >= Z_VOLTAR; i--)
    {
        if (i == Z_MENOS) x -= E(34); // espaco do numero do volume
        q.right = x; q.left = x -= E(larg[i - 1]);
        if (i == z) return q;
    }
    q.left = E(4); q.right = x - E(2);
    return q;
}

static void AtualizarDicas()
{
    if (!dica) return;
    TOOLINFOW t{ sizeof t }; t.hwnd = eu;
    for (int i = 0; i < Z_TOTAL; i++) { t.uId = i; t.rect = RectZona(i); SendMessageW(dica, TTM_NEWTOOLRECTW, 0, (LPARAM)&t); }
}

// Dica ao passar o mouse na capa ou no nome: musica, artista e album, um por linha.
static void DicaDaMusica(std::wstring const& t)
{
    if (t == textoDica) return;
    textoDica = t;
    TOOLINFOW i{ sizeof i }; i.hwnd = eu; i.uId = Z_ABRIR; i.lpszText = textoDica.data();
    SendMessageW(dica, TTM_UPDATETIPTEXTW, 0, (LPARAM)&i);
}

static void CriarFontes()
{
    for (HFONT f : { fTitulo, fTexto, fIcone }) if (f) DeleteObject(f);
    auto nova = [](int px, int peso, const wchar_t* nome, BYTE q) { return CreateFontW(-E(px), 0, 0, 0, peso, 0, 0, 0, DEFAULT_CHARSET, 0, 0, q, 0, nome); };
    fTitulo = nova(12, 600, L"Segoe UI", CLEARTYPE_QUALITY);
    fTexto = nova(11, 400, L"Segoe UI", CLEARTYPE_QUALITY);
    fIcone = nova(14, 400, L"Segoe Fluent Icons", ANTIALIASED_QUALITY);
}

// A barra passou para cima do widget? Sobe de novo na hora.
static void SubirSeCoberto(HWND barra)
{
    if (menuAberto || !IsWindowVisible(eu)) return;
    for (HWND w = GetWindow(eu, GW_HWNDPREV); w; w = GetWindow(w, GW_HWNDPREV))
        if (w == barra) { SetWindowPos(eu, HWND_TOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE); return; }
}

static void CALLBACK AoReordenar(HWINEVENTHOOK, DWORD, HWND h, LONG, LONG, DWORD, DWORD)
{
    if (h == GetDesktopWindow()) SubirSeCoberto(FindWindowW(L"Shell_TrayWnd", nullptr));
}

// Clicar na barra a traz para cima das outras janelas. Escuta so a linha de execucao dela.
static void VigiarBarra(HWND barra)
{
    static HWND atual; static HWINEVENTHOOK g;
    if (barra == atual) return;
    if (g) UnhookWinEvent(g);
    DWORD pid = 0, linha = GetWindowThreadProcessId(barra, &pid);
    g = SetWinEventHook(EVENT_OBJECT_REORDER, EVENT_OBJECT_REORDER, nullptr, AoReordenar, pid, linha, WINEVENT_OUTOFCONTEXT);
    atual = barra;
}

static void Posicionar()
{
    HWND barra = FindWindowW(L"Shell_TrayWnd", nullptr);
    RECT r;
    if (!barra || !GetWindowRect(barra, &r)) return;
    VigiarBarra(barra);
    if (TelaCheia(barra)) { if (IsWindowVisible(eu)) ShowWindow(eu, SW_HIDE); return; }

    int d = GetDpiForWindow(barra);
    if (d && d != dpi) { dpi = d; CriarFontes(); PostMessageW(eu, WM_MUSICA, 0, 0); }

    int esq = r.left + (!cobrirClima && ClimaLigado() ? (climaDireita > r.left ? climaDireita - r.left + E(2) : E(160)) : 0);
    int larg = E(LARGURA);
    HWND icones = FindWindowExW(barra, nullptr, L"ReBarWindow32", nullptr);
    RECT ri;
    if (icones && GetWindowRect(icones, &ri) && ri.left - E(6) - esq < larg) larg = (std::max)(E(MINIMA), (int)ri.left - E(6) - esq);

    RECT novo{ esq, r.top + 1, esq + larg, r.bottom }, atual; // +1 preserva a linha fina da barra
    GetWindowRect(eu, &atual);
    bool mudou = !EqualRect(&novo, &atual), visivel = IsWindowVisible(eu), coberto = false;
    // so sobe se a barra estiver por cima, para nunca passar na frente de menus e dicas
    if (!menuAberto) for (HWND w = GetWindow(eu, GW_HWNDPREV); w; w = GetWindow(w, GW_HWNDPREV)) if (w == barra) { coberto = true; break; }
    if (mudou || !visivel || coberto)
    {
        SetWindowPos(eu, HWND_TOPMOST, novo.left, novo.top, larg, novo.bottom - novo.top, SWP_NOACTIVATE | SWP_SHOWWINDOW | (menuAberto ? SWP_NOZORDER : 0));
        if (mudou) { InvalidateRect(eu, nullptr, FALSE); AtualizarDicas(); }
    }
}

static void CopiarCor()
{
    if (!IsWindowVisible(eu)) return;
    RECT r; GetWindowRect(eu, &r);
    HDC dc = GetDC(nullptr);
    COLORREF a = GetPixel(dc, r.right + 2, r.bottom - 3), b = GetPixel(dc, r.right + 4, r.bottom - 6);
    ReleaseDC(nullptr, dc);
    if (a == CLR_INVALID || a != b || a == fundo) return;
    fundo = a;
    InvalidateRect(eu, nullptr, FALSE);
}

// Pergunta a propria barra onde termina o botao do clima (a largura varia com o texto).
static winrt::fire_and_forget MedirClima()
{
    HWND h = eu;
    co_await winrt::resume_background();
    int direita = 0;
    try
    {
        auto ui = winrt::create_instance<IUIAutomation>(CLSID_CUIAutomation);
        com_ptr<IUIAutomationElement> raiz, bot;
        com_ptr<IUIAutomationCondition> cond;
        VARIANT v; v.vt = VT_BSTR; v.bstrVal = SysAllocString(L"WidgetsButton");
        ui->CreatePropertyCondition(UIA_AutomationIdPropertyId, v, cond.put());
        VariantClear(&v);
        if (SUCCEEDED(ui->ElementFromHandle(FindWindowW(L"Shell_TrayWnd", nullptr), raiz.put())) && raiz && cond
            && SUCCEEDED(raiz->FindFirst(TreeScope_Descendants, cond.get(), bot.put())) && bot)
        {
            RECT r;
            if (SUCCEEDED(bot->get_CurrentBoundingRectangle(&r)) && r.right > r.left) direita = r.right;
        }
    }
    catch (...) {}
    PostMessageW(h, WM_CLIMA, direita, 0);
}

// ---------- volume (so do Spotify, o mesmo do Mixer) ----------

struct OuvinteAudio : winrt::implements<OuvinteAudio, IAudioSessionEvents>
{
    HRESULT __stdcall OnDisplayNameChanged(LPCWSTR, LPCGUID) noexcept override { return S_OK; }
    HRESULT __stdcall OnIconPathChanged(LPCWSTR, LPCGUID) noexcept override { return S_OK; }
    HRESULT __stdcall OnSimpleVolumeChanged(float, BOOL, LPCGUID) noexcept override { PostMessageW(eu, WM_VOLUME, 0, 0); return S_OK; }
    HRESULT __stdcall OnChannelVolumeChanged(DWORD, float*, DWORD, LPCGUID) noexcept override { return S_OK; }
    HRESULT __stdcall OnGroupingParamChanged(LPCGUID, LPCGUID) noexcept override { return S_OK; }
    HRESULT __stdcall OnStateChanged(AudioSessionState e) noexcept override { if (e == AudioSessionStateExpired) PostMessageW(eu, WM_AUDIO, 0, 0); return S_OK; }
    HRESULT __stdcall OnSessionDisconnected(AudioSessionDisconnectReason) noexcept override { PostMessageW(eu, WM_AUDIO, 0, 0); return S_OK; }
};
struct Som { com_ptr<IAudioSessionControl> controle; com_ptr<ISimpleAudioVolume> vol; com_ptr<IAudioSessionEvents> ouvinte; };
static std::vector<Som> sons;

static void SoltarAudio()
{
    for (auto& s : sons) s.controle->UnregisterAudioSessionNotification(s.ouvinte.get());
    sons.clear();
}

static void LerVolume()
{
    float v = -1;
    if (!sons.empty() && FAILED(sons[0].vol->GetMasterVolume(&v))) v = -1;
    if (v != volume) { volume = v; InvalidateRect(eu, nullptr, FALSE); }
}

static void LigarAudio()
{
    SoltarAudio();
    com_ptr<IMMDeviceEnumerator> en;
    com_ptr<IMMDeviceCollection> aps;
    UINT n = 0;
    if (SUCCEEDED(CoCreateInstance(__uuidof(MMDeviceEnumerator), nullptr, CLSCTX_ALL, IID_PPV_ARGS(en.put())))
        && SUCCEEDED(en->EnumAudioEndpoints(eRender, DEVICE_STATE_ACTIVE, aps.put()))) aps->GetCount(&n);
    for (UINT i = 0; i < n; i++)
    {
        com_ptr<IMMDevice> ap; com_ptr<IAudioSessionManager2> ger; com_ptr<IAudioSessionEnumerator> ss;
        int q = 0;
        if (FAILED(aps->Item(i, ap.put())) || FAILED(ap->Activate(__uuidof(IAudioSessionManager2), CLSCTX_ALL, nullptr, ger.put_void()))
            || FAILED(ger->GetSessionEnumerator(ss.put()))) continue;
        ss->GetCount(&q);
        for (int k = 0; k < q; k++)
        {
            Som s; DWORD pid = 0;
            if (FAILED(ss->GetSession(k, s.controle.put()))) continue;
            auto c2 = s.controle.try_as<IAudioSessionControl2>();
            if (!c2 || FAILED(c2->GetProcessId(&pid)) || !pid || !EhSpotify(pid)) continue;
            s.vol = s.controle.try_as<ISimpleAudioVolume>();
            if (!s.vol) continue;
            s.ouvinte = winrt::make<OuvinteAudio>();
            s.controle->RegisterAudioSessionNotification(s.ouvinte.get());
            sons.push_back(std::move(s));
        }
    }
    LerVolume();
}

static void MudarVolume(int passos)
{
    if (sons.empty()) LigarAudio();
    float v = 0;
    if (sons.empty() || FAILED(sons[0].vol->GetMasterVolume(&v))) return;
    v = std::clamp(std::round((v + passos * 0.05f) * 100) / 100, 0.0f, 1.0f);
    for (auto& s : sons) s.vol->SetMasterVolume(v, nullptr);
    LerVolume();
}

// ---------- musica ----------

static void LerCapa(winrt::Windows::Storage::Streams::IRandomAccessStream const& fluxo, Dados& d, int lado)
{
    com_ptr<IStream> st;
    winrt::check_hresult(CreateStreamOverRandomAccessStream(winrt::get_unknown(fluxo), IID_PPV_ARGS(st.put())));
    auto fab = winrt::create_instance<IWICImagingFactory>(CLSID_WICImagingFactory);
    com_ptr<IWICBitmapDecoder> dec; com_ptr<IWICBitmapFrameDecode> q; com_ptr<IWICBitmapSource> src;
    winrt::check_hresult(fab->CreateDecoderFromStream(st.get(), nullptr, WICDecodeMetadataCacheOnDemand, dec.put()));
    winrt::check_hresult(dec->GetFrame(0, q.put()));
    UINT w = 0, h = 0; q->GetSize(&w, &h);
    // 300x300 do Spotify: a capa fica no topo e ha uma faixa embaixo; nos outros, corta no quadrado central
    int l = (int)(std::min)(w, h);
    WICRect corte{ (int)(w - l) / 2, (int)(h - l) / 2, l, l };
    if (w == 300 && h == 300) corte = { 34, 1, 232, 232 };
    com_ptr<IWICBitmapClipper> cl; com_ptr<IWICBitmapScaler> es; com_ptr<IWICFormatConverter> cv;
    fab->CreateBitmapClipper(cl.put()); fab->CreateBitmapScaler(es.put()); fab->CreateFormatConverter(cv.put());
    winrt::check_hresult(cl->Initialize(q.get(), &corte));
    winrt::check_hresult(es->Initialize(cl.get(), lado, lado, WICBitmapInterpolationModeFant));
    winrt::check_hresult(cv->Initialize(es.get(), GUID_WICPixelFormat32bppBGR, WICBitmapDitherTypeNone, nullptr, 0, WICBitmapPaletteTypeCustom));
    d.capa.resize(lado * lado * 4);
    winrt::check_hresult(cv->CopyPixels(nullptr, lado * 4, (UINT)d.capa.size(), d.capa.data()));
    d.lado = lado;
}

static winrt::fire_and_forget Buscar(mc::GlobalSystemMediaTransportControlsSession s, unsigned v, int lado, HWND h)
{
    co_await winrt::resume_background();
    auto d = std::make_unique<Dados>();
    d->vez = v;
    try
    {
        auto p = co_await s.TryGetMediaPropertiesAsync();
        d->titulo = p.Title(); d->artista = p.Artist(); d->album = p.AlbumTitle();
        if (auto t = p.Thumbnail())
        {
            try { auto f = co_await t.OpenReadAsync(); LerCapa(f, *d, lado); f.Close(); }
            catch (...) { d->capa.clear(); }
        }
    }
    catch (...) { co_return; }
    if (PostMessageW(h, WM_DADOS, 0, (LPARAM)d.get())) d.release();
}

static winrt::fire_and_forget Iniciar(HWND h)
{
    co_await winrt::resume_background();
    void* p = nullptr;
    try { p = winrt::detach_abi(co_await mc::GlobalSystemMediaTransportControlsSessionManager::RequestAsync()); }
    catch (...) {}
    PostMessageW(h, WM_GERENTE, 0, (LPARAM)p);
}

static void LerEstado()
{
    bool t = false;
    try { if (sessao) t = sessao.GetPlaybackInfo().PlaybackStatus() == mc::GlobalSystemMediaTransportControlsSessionPlaybackStatus::Playing; }
    catch (...) {}
    if (t != tocando) { tocando = t; InvalidateRect(eu, nullptr, FALSE); }
    if (sons.empty()) LigarAudio();
}

static void EscolherSessao()
{
    revMusica.revoke(); revEstado.revoke();
    sessao = nullptr;
    HWND h = eu;
    try
    {
        for (auto const& s : gerente.GetSessions())
        {
            std::wstring id{ s.SourceAppUserModelId() };
            CharLowerW(id.data());
            if (id.find(L"spotify") == std::wstring::npos) continue;
            sessao = s;
            revMusica = s.MediaPropertiesChanged(winrt::auto_revoke, [h](auto&&, auto&&) { PostMessageW(h, WM_MUSICA, 0, 0); });
            revEstado = s.PlaybackInfoChanged(winrt::auto_revoke, [h](auto&&, auto&&) { PostMessageW(h, WM_ESTADO, 0, 0); });
            break;
        }
    }
    catch (...) { sessao = nullptr; }
    if (sessao) PostMessageW(eu, WM_MUSICA, 0, 0);
    else
    {
        vez++; // descarta buscas em andamento
        titulo = L"Spotify"; artista = Tx(X_CLIQUE); capa.clear();
        DicaDaMusica(Tx(X_D_ABRIR));
        SoltarAudio(); volume = -1;
        InvalidateRect(eu, nullptr, FALSE);
    }
    LerEstado();
    CuidarDoBotao();
}

static winrt::fire_and_forget Midia(int cmd) // 11 passar, 12 voltar, 14 tocar/pausar
{
    bool feito = false;
    auto s = sessao;
    HWND j = JanelaSpotify();
    if (!s && !j) { AbrirSpotify(); co_return; }
    co_await winrt::resume_background();
    try
    {
        if (s) feito = cmd == 11 ? co_await s.TrySkipNextAsync() : cmd == 12 ? co_await s.TrySkipPreviousAsync() : co_await s.TryTogglePlayPauseAsync();
    }
    catch (...) {}
    if (!feito && j) PostMessageW(j, WM_APPCOMMAND, (WPARAM)j, cmd << 16);
}

// ---------- desenho ----------

static void PintarRedondo(BYTE* px, int larg, int alt, RECT r, int raio, COLORREF cor, int alfa, const BYTE* img)
{
    int w = r.right - r.left, h = r.bottom - r.top;
    for (int y = 0; y < h; y++) for (int x = 0; x < w; x++)
    {
        int X = r.left + x, Y = r.top + y;
        if (X < 0 || Y < 0 || X >= larg || Y >= alt) continue;
        float dx = (std::max)({ raio - x - 0.5f, x + 0.5f - (w - raio), 0.0f }), dy = (std::max)({ raio - y - 0.5f, y + 0.5f - (h - raio), 0.0f });
        float c = std::clamp(raio + 0.5f - std::sqrt(dx * dx + dy * dy), 0.0f, 1.0f) * alfa / 255;
        BYTE* p = px + (Y * larg + X) * 4;
        const BYTE cheia[3] = { GetBValue(cor), GetGValue(cor), GetRValue(cor) };
        const BYTE* o = img ? img + (y * w + x) * 4 : cheia;
        for (int k = 0; k < 3; k++) p[k] = (BYTE)(p[k] + (o[k] - p[k]) * c + 0.5f);
    }
}

static void Pintar(HDC tela)
{
    RECT r; GetClientRect(eu, &r);
    BITMAPINFO bi{ { sizeof(BITMAPINFOHEADER), r.right, -r.bottom, 1, 32, BI_RGB } };
    BYTE* px = nullptr;
    HDC dc = CreateCompatibleDC(tela);
    HBITMAP bmp = CreateDIBSection(tela, &bi, DIB_RGB_COLORS, (void**)&px, nullptr, 0);
    if (!dc || !bmp) { if (bmp) DeleteObject(bmp); if (dc) DeleteDC(dc); return; }
    HGDIOBJ antigo = SelectObject(dc, bmp);
    HBRUSH b = CreateSolidBrush(fundo); FillRect(dc, &r, b); DeleteObject(b);
    GdiFlush();

    int fr = GetRValue(fundo), fg = GetGValue(fundo), fb = GetBValue(fundo);
    bool claro = fr * 299 + fg * 587 + fb * 114 > 140000;
    int t = claro ? 0 : 255;
    COLORREF forte = RGB(t, t, t), fraca = RGB((t * 7 + fr * 3) / 10, (t * 7 + fg * 3) / 10, (t * 7 + fb * 3) / 10);

    if (sobre != Z_NADA) PintarRedondo(px, r.right, r.bottom, RectZona(sobre), E(4), forte, sobre == apertado ? 45 : 22, nullptr);
    RECT a = RectZona(Z_ABRIR);
    int lado = E(32), topo = (a.top + a.bottom - lado) / 2;
    RECT q{ a.left + E(6), topo, a.left + E(6) + lado, topo + lado };
    bool temCapa = !capa.empty() && capaLado == lado;
    PintarRedondo(px, r.right, r.bottom, q, E(4), RGB(30, 185, 84), 255, temCapa ? capa.data() : nullptr);

    SetBkMode(dc, TRANSPARENT);
    auto texto = [&](HFONT f, COLORREF c, const wchar_t* s, RECT z, UINT op) { SelectObject(dc, f); SetTextColor(dc, c); DrawTextW(dc, s, -1, &z, op | DT_SINGLELINE | DT_NOPREFIX); };
    int meio = (a.top + a.bottom) / 2, x = q.right + E(8);
    if (!temCapa) texto(fIcone, RGB(255, 255, 255), L"\uE8D6", q, DT_CENTER | DT_VCENTER);
    texto(fTitulo, forte, titulo.c_str(), { x, meio - E(17), a.right - E(4), meio }, DT_BOTTOM | DT_END_ELLIPSIS);
    texto(fTexto, fraca, (aviso.empty() ? artista : aviso).c_str(), { x, meio, a.right - E(4), meio + E(16) }, DT_TOP | DT_END_ELLIPSIS);
    const wchar_t* icones[] = { L"\uE892", tocando ? L"\uE769" : L"\uE768", L"\uE893", L"\uE738", L"\uE710", L"\uE90B" };
    for (int i = Z_VOLTAR; i <= Z_LISTAS; i++) texto(fIcone, forte, icones[i - 1], RectZona(i), DT_CENTER | DT_VCENTER);
    std::wstring v = volume < 0 ? L"--" : std::to_wstring((int)std::lround(volume * 100)) + L"%";
    texto(fTexto, forte, v.c_str(), { RectZona(Z_MENOS).right, a.top, RectZona(Z_MAIS).left, a.bottom }, DT_CENTER | DT_VCENTER);

    BitBlt(tela, 0, 0, r.right, r.bottom, dc, 0, 0, SRCCOPY);
    SelectObject(dc, antigo);
    DeleteObject(bmp);
    DeleteDC(dc);
}

#include "playlists.h"

// ---------- menus e opcoes ----------

static const wchar_t* OPCOES = L"Software\\Batuque";
static bool Opcao(const wchar_t* nome, DWORD v)
{
    DWORD n = sizeof v;
    RegGetValueW(HKEY_CURRENT_USER, OPCOES, nome, RRF_RT_REG_DWORD, nullptr, &v, &n);
    return v != 0;
}
static void Alternar(bool& o, const wchar_t* nome)
{
    o = !o;
    DWORD v = o;
    RegSetKeyValueW(HKEY_CURRENT_USER, OPCOES, nome, REG_DWORD, &v, sizeof v);
}

static int MostrarMenu(HMENU m, int x)
{
    RECT r; GetWindowRect(eu, &r);
    HWND antes = GetForegroundWindow();
    menuAberto = true;
    TrazerParaFrente(eu); // sem isto o menu nao fecha ao clicar fora
    int op = TrackPopupMenuEx(m, TPM_RETURNCMD | TPM_BOTTOMALIGN | TPM_RIGHTBUTTON, x, r.top - E(6), eu, nullptr);
    menuAberto = false;
    DestroyMenu(m);
    if (antes && antes != eu && GetForegroundWindow() == eu && !IsIconic(antes)) TrazerParaFrente(antes); // devolve o foco
    return op;
}

static void Avisar(const wchar_t* t, int ms = 0)
{
    aviso = t;
    KillTimer(eu, T_AVISO);
    if (ms) SetTimer(eu, T_AVISO, ms, nullptr);
    InvalidateRect(eu, nullptr, FALSE);
}

static void MenuListas()
{
    for (;;)
    {
        HMENU m = CreatePopupMenu();
        AppendMenuW(m, MF_STRING | MF_GRAYED, 0, Tx(X_RECENTES));
        for (size_t i = 0; i < listas.size(); i++)
        {
            std::wstring n;
            for (wchar_t c : listas[i].nome) { n += c; if (c == L'&') n += c; }
            AppendMenuW(m, MF_STRING, 10 + i, n.c_str());
        }
        AppendMenuW(m, MF_SEPARATOR, 0, nullptr);
        AppendMenuW(m, MF_STRING | (quererInteligente ? MF_CHECKED : 0), 1, Tx(X_INTELIGENTE));
        AppendMenuW(m, MF_STRING | (quererMix ? MF_CHECKED : 0), 2, Tx(X_MIX));
        int op = MostrarMenu(m, menuEm.x);
        if (op == 1) { Alternar(quererInteligente, L"Inteligente"); continue; }
        if (op == 2) { Alternar(quererMix, L"Mix"); continue; }
        if (op >= 10)
        {
            Lista l = listas[op - 10];
            listas.erase(listas.begin() + (op - 10));
            listas.insert(listas.begin(), l);
            automatizando = true;
            Avisar(Tx(X_ABRINDO));
            Automatizar(eu, l, quererInteligente, quererMix);
        }
        return;
    }
}

static void PedirListas()
{
    if (automatizando) return;
    RECT z = RectZona(Z_LISTAS); menuEm = { z.left, z.top }; ClientToScreen(eu, &menuEm);
    if (listasValidas) { MenuListas(); return; }
    automatizando = true;
    Avisar(Tx(X_BUSCANDO));
    Automatizar(eu, {}, false, false);
}

static bool InicioLigado() { return RegGetValueW(HKEY_CURRENT_USER, RUN, L"Batuque", RRF_RT_REG_SZ, nullptr, nullptr, nullptr) == ERROR_SUCCESS; }

static void GravarInicio()
{
    wchar_t exe[MAX_PATH]; // o nome real do arquivo, que pode ser "Batuque (1).exe"
    DWORD n = GetModuleFileNameW(nullptr, exe, MAX_PATH);
    if (!n || n == MAX_PATH) return;
    std::wstring c = L"\"" + std::wstring(exe) + L"\"";
    RegSetKeyValueW(HKEY_CURRENT_USER, RUN, L"Batuque", REG_SZ, c.c_str(), (DWORD)(c.size() + 1) * 2);
}

// O arquivo mudou de lugar ou de nome? Aponta o inicio automatico para o que esta rodando agora.
static void CorrigirInicio()
{
    wchar_t c[MAX_PATH + 3]; DWORD n = sizeof c;
    if (RegGetValueW(HKEY_CURRENT_USER, RUN, L"Batuque", RRF_RT_REG_SZ, nullptr, c, &n) != ERROR_SUCCESS) return;
    std::wstring s = c;
    if (s.size() > 2 && s.front() == L'"' && s.back() == L'"') s = s.substr(1, s.size() - 2);
    if (GetFileAttributesW(s.c_str()) == INVALID_FILE_ATTRIBUTES) GravarInicio();
}

static void Menu()
{
    bool inicio = InicioLigado();
    HMENU m = CreatePopupMenu();
    AppendMenuW(m, MF_STRING | (inicio ? MF_CHECKED : 0), 1, Tx(X_INICIAR));
    AppendMenuW(m, MF_STRING | (sumir ? MF_CHECKED : 0), 2, Tx(X_SUMIR));
    AppendMenuW(m, MF_STRING | (cobrirClima ? MF_CHECKED : 0) | (ClimaLigado() ? 0 : MF_GRAYED), 4, Tx(X_CLIMA));
    AppendMenuW(m, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(m, MF_STRING, 3, Tx(X_FECHAR));
    POINT p; GetCursorPos(&p);
    int op = MostrarMenu(m, p.x);
    if (op == 1)
    {
        if (inicio) RegDeleteKeyValueW(HKEY_CURRENT_USER, RUN, L"Batuque");
        else GravarInicio();
    }
    else if (op == 2)
    {
        Alternar(sumir, L"SumirAoMinimizar");
        CuidarDoBotao();
    }
    else if (op == 4) { Alternar(cobrirClima, L"CobrirClima"); Posicionar(); }
    else if (op == 3) DestroyWindow(eu);
}

// ---------- janela ----------

static void RegistrarBarra(bool ligar)
{
    APPBARDATA a{ sizeof a }; a.hWnd = eu; a.uCallbackMessage = WM_BARRA; // so para saber de tela cheia; nao reserva espaco
    SHAppBarMessage(ligar ? ABM_NEW : ABM_REMOVE, &a);
}

static void CALLBACK AoEvento(HWINEVENTHOOK, DWORD ev, HWND h, LONG, LONG, DWORD, DWORD)
{
    if (ev == EVENT_SYSTEM_FOREGROUND)
    {
        Posicionar();
        if (listasValidas && EhJanelaSpotify(h)) listasValidas = false; // voce pode ter trocado de playlist por la
    }
    else if (h == removido || EhJanelaSpotify(h)) { janelaSp = h; CuidarDoBotao(); }
}

static int ZonaEm(POINT p)
{
    for (int i = 0; i < Z_TOTAL; i++) { RECT r = RectZona(i); if (PtInRect(&r, p)) return i; }
    return Z_NADA;
}

static LRESULT CALLBACK Proc(HWND h, UINT m, WPARAM w, LPARAM l)
{
    if (m == msgBarraCriada && m) { RegistrarBarra(true); MedirClima(); Posicionar(); CuidarDoBotao(); return 0; }
    POINT p{ GET_X_LPARAM(l), GET_Y_LPARAM(l) };
    switch (m)
    {
    case WM_PAINT: { PAINTSTRUCT ps; Pintar(BeginPaint(h, &ps)); EndPaint(h, &ps); return 0; }
    case WM_ERASEBKGND: return 1;
    case WM_NOTIFY:
    {
        auto n = (NMHDR*)l;
        if (n->hwndFrom != dica || n->code != TTN_SHOW) break;
        // abre a dica acima do player, para nao cobrir o proprio texto
        RECT d, j, z = RectZona((int)n->idFrom);
        GetWindowRect(dica, &d); GetWindowRect(h, &j);
        SetWindowPos(dica, HWND_TOPMOST, j.left + z.left, j.top - E(6) - (d.bottom - d.top), 0, 0, SWP_NOSIZE | SWP_NOACTIVATE);
        return TRUE;
    }
    case WM_MOUSEACTIVATE: return MA_NOACTIVATE;
    case WM_MOUSEMOVE:
    {
        if (!mouseDentro)
        {
            mouseDentro = true;
            TRACKMOUSEEVENT t{ sizeof t, TME_LEAVE, h }; TrackMouseEvent(&t);
            LigarAudio(); // confere o volume (ex.: troca de fone para caixa)
        }
        int z = ZonaEm(p);
        if (z != sobre) { sobre = z; InvalidateRect(h, nullptr, FALSE); }
        return 0;
    }
    case WM_MOUSELEAVE: mouseDentro = false; sobre = apertado = Z_NADA; InvalidateRect(h, nullptr, FALSE); return 0;
    case WM_LBUTTONDOWN: apertado = ZonaEm(p); InvalidateRect(h, nullptr, FALSE); return 0;
    case WM_LBUTTONUP:
    {
        int z = ZonaEm(p); bool vale = z == apertado;
        apertado = Z_NADA; InvalidateRect(h, nullptr, FALSE);
        if (vale && ((w & MK_SHIFT) || z == Z_LISTAS)) PedirListas();
        else if (vale) switch (z)
        {
        case Z_ABRIR: AlternarSpotify(); break;
        case Z_VOLTAR: Midia(12); break;
        case Z_PLAY: Midia(14); break;
        case Z_PASSAR: Midia(11); break;
        case Z_MENOS: MudarVolume(-1); break;
        case Z_MAIS: MudarVolume(1); break;
        }
        return 0;
    }
    case WM_RBUTTONUP: Menu(); return 0;
    case WM_MOUSEWHEEL:
        rodaResto += GET_WHEEL_DELTA_WPARAM(w);
        if (int n = rodaResto / WHEEL_DELTA) { rodaResto -= n * WHEEL_DELTA; MudarVolume(n); }
        return 0;

    case WM_GERENTE:
        if (!l) { SetTimer(h, T_TENTAR, 5000, nullptr); return 0; }
        gerente = { (void*)l, winrt::take_ownership_from_abi };
        revSessoes = gerente.SessionsChanged(winrt::auto_revoke, [h](auto&&, auto&&) { PostMessageW(h, WM_SESSOES, 0, 0); });
        EscolherSessao();
        return 0;
    case WM_SESSOES: if (gerente) EscolherSessao(); return 0;
    case WM_MUSICA: SetTimer(h, T_BUSCAR, 120, nullptr); return 0; // junta avisos repetidos
    case WM_ESTADO: LerEstado(); return 0;
    case WM_VOLUME: LerVolume(); return 0;
    case WM_AUDIO: LigarAudio(); return 0;
    case WM_BARRA: Posicionar(); return 0;
    case WM_LISTAS:
    {
        std::unique_ptr<Resposta> r((Resposta*)l);
        automatizando = false;
        CuidarDoBotao();
        bool lendo = r->tocou.empty() && !r->listas.empty();
        if (r->ok) Avisar(L"");
        else Avisar(Tx(X_FALHOU), 4000);
        if (lendo) { listas = std::move(r->listas); listasValidas = true; MenuListas(); }
        return 0;
    }
    case WM_CLIMA: climaDireita = (int)w; Posicionar(); SetTimer(h, T_COR, 300, nullptr); return 0;
    case WM_DADOS:
    {
        std::unique_ptr<Dados> d((Dados*)l);
        if (d->vez != vez) return 0;
        bool nova = d->titulo != titulo || d->artista != artista;
        titulo = d->titulo.empty() ? L"Spotify" : d->titulo; artista = d->artista;
        capa = std::move(d->capa); capaLado = d->lado;
        if (nova)
        {
            SetTimer(h, T_CAPA, 2000, nullptr); // a capa as vezes chega depois do nome
            if (removido) SetTimer(h, T_BOTAO, 500, nullptr);
        }
        std::wstring linhas = titulo;
        for (auto* s : { &d->artista, &d->album }) if (!s->empty()) linhas += L"\n" + *s;
        DicaDaMusica(linhas);
        InvalidateRect(h, nullptr, FALSE);
        return 0;
    }
    case WM_TIMER:
        if (w == T_VIGIA) { Posicionar(); if (++voltas % 30 == 0) { CopiarCor(); if (voltas % 150 == 0) MedirClima(); } return 0; }
        if (w != T_ABRIR) KillTimer(h, w);
        if (w == T_BUSCAR || w == T_CAPA) { if (sessao) Buscar(sessao, ++vez, E(32), h); }
        else if (w == T_COR) CopiarCor();
        else if (w == T_TENTAR) Iniciar(h);
        else if (w == T_BOTAO) CuidarDoBotao();
        else if (w == T_AVISO) Avisar(L"");
        else if (w == T_ABRIR)
        {
            HWND j = JanelaSpotify();
            if (j) ShowWindowAsync(j, SW_SHOWMAXIMIZED);
            if (j || GetTickCount64() > maximizarAte) KillTimer(h, T_ABRIR);
        }
        return 0;
    case WM_DISPLAYCHANGE: case WM_SETTINGCHANGE: case WM_THEMECHANGED: case WM_DWMCOLORIZATIONCOLORCHANGED:
        Posicionar(); MedirClima(); SetTimer(h, T_COR, 1500, nullptr);
        break;
    case WM_DESTROY: DevolverBotao(); RegistrarBarra(false); SoltarAudio(); PostQuitMessage(0); return 0;
    }
    return DefWindowProcW(h, m, w, l);
}

int WINAPI wWinMain(HINSTANCE inst, HINSTANCE, LPWSTR, int)
{
    CreateMutexW(nullptr, TRUE, L"Batuque_unico");
    if (GetLastError() == ERROR_ALREADY_EXISTS) return 0;
    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    winrt::init_apartment(winrt::apartment_type::single_threaded);

    // modo de eficiencia do Windows: menos energia e nucleos economicos
    PROCESS_POWER_THROTTLING_STATE eco{ PROCESS_POWER_THROTTLING_CURRENT_VERSION, PROCESS_POWER_THROTTLING_EXECUTION_SPEED, PROCESS_POWER_THROTTLING_EXECUTION_SPEED };
    SetProcessInformation(GetCurrentProcess(), ProcessPowerThrottling, &eco, sizeof eco);
    // menus seguem o tema escuro (funcoes 135/136 do uxtheme)
    if (HMODULE ux = LoadLibraryW(L"uxtheme.dll"))
    {
        if (auto f = (int(WINAPI*)(int))GetProcAddress(ux, MAKEINTRESOURCEA(135))) f(1);
        if (auto f = (void(WINAPI*)())GetProcAddress(ux, MAKEINTRESOURCEA(136))) f();
    }

    CorrigirInicio();
    EscolherIdioma();
    artista = Tx(X_CLIQUE);
    sumir = Opcao(L"SumirAoMinimizar", 1); quererInteligente = Opcao(L"Inteligente", 1); quererMix = Opcao(L"Mix", 1); cobrirClima = Opcao(L"CobrirClima", 0);
    msgBarraCriada = RegisterWindowMessageW(L"TaskbarCreated");
    WNDCLASSW c{}; c.lpfnWndProc = Proc; c.hInstance = inst; c.lpszClassName = L"Batuque"; c.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    RegisterClassW(&c);
    CriarFontes();
    eu = CreateWindowExW(WS_EX_TOOLWINDOW | WS_EX_TOPMOST | WS_EX_NOACTIVATE, c.lpszClassName, L"Batuque", WS_POPUP, 0, 0, 0, 0, nullptr, nullptr, inst, nullptr);
    if (!eu) return 1;
    if (SUCCEEDED(CoCreateInstance(CLSID_TaskbarList, nullptr, CLSCTX_ALL, IID_PPV_ARGS(lista.put()))) && FAILED(lista->HrInit())) lista = nullptr;

    dica = CreateWindowExW(WS_EX_TOPMOST, TOOLTIPS_CLASSW, nullptr, WS_POPUP | TTS_ALWAYSTIP | TTS_NOPREFIX, 0, 0, 0, 0, eu, nullptr, inst, nullptr);
    SetWindowTheme(dica, L"DarkMode_Explorer", nullptr);
    SendMessageW(dica, TTM_SETMAXTIPWIDTH, 0, E(400)); // permite varias linhas
    for (int i = 0; i < Z_TOTAL; i++)
    {
        TOOLINFOW t{ sizeof t, TTF_SUBCLASS, eu, (UINT_PTR)i }; t.lpszText = (LPWSTR)Tx(X_D_ABRIR + i);
        SendMessageW(dica, TTM_ADDTOOLW, 0, (LPARAM)&t);
    }

    HWINEVENTHOOK g1 = SetWinEventHook(EVENT_SYSTEM_FOREGROUND, EVENT_SYSTEM_FOREGROUND, nullptr, AoEvento, 0, 0, WINEVENT_OUTOFCONTEXT | WINEVENT_SKIPOWNPROCESS);
    HWINEVENTHOOK g2 = SetWinEventHook(EVENT_SYSTEM_MINIMIZESTART, EVENT_SYSTEM_MINIMIZEEND, nullptr, AoEvento, 0, 0, WINEVENT_OUTOFCONTEXT | WINEVENT_SKIPOWNPROCESS);
    RegistrarBarra(true);
    Posicionar();
    MedirClima();
    Iniciar(eu);
    CuidarDoBotao();
    SetCoalescableTimer(eu, T_VIGIA, 2000, nullptr, 1000); // rede de seguranca, bem espacada

    MSG m;
    while (GetMessageW(&m, nullptr, 0, 0) > 0) { TranslateMessage(&m); DispatchMessageW(&m); }
    UnhookWinEvent(g1); UnhookWinEvent(g2);
    ExitProcess(0); // o Windows recolhe o resto
}
