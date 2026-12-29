// Textos do widget e nomes dos botoes do Spotify. Ordem: pt, en, es, fr, de, it.
#pragma once

enum Texto { X_INICIAR, X_SUMIR, X_CLIMA, X_FECHAR, X_CLIQUE, X_RECENTES, X_INTELIGENTE, X_MIX, X_ABRINDO, X_BUSCANDO, X_FALHOU,
             X_D_ABRIR, X_D_VOLTAR, X_D_PLAY, X_D_PASSAR, X_D_MENOS, X_D_MAIS, X_D_LISTAS, X_TOTAL };
static const int IDIOMAS = 6;
static int idioma = 1;

static const wchar_t* TEXTOS[X_TOTAL][IDIOMAS] = {
    { L"Iniciar com o Windows", L"Start with Windows", L"Iniciar con Windows", L"Démarrer avec Windows", L"Mit Windows starten", L"Avvia con Windows" },
    { L"Ao minimizar, deixar o Spotify só aqui", L"When minimized, keep Spotify only here", L"Al minimizar, dejar Spotify solo aquí", L"Une fois réduit, garder Spotify seulement ici", L"Minimiertes Spotify nur hier anzeigen", L"Se ridotto a icona, tieni Spotify solo qui" },
    { L"Ficar em cima do clima", L"Cover the weather", L"Ponerse encima del tiempo", L"Se placer sur la météo", L"Wetter überdecken", L"Copri il meteo" },
    { L"Fechar widget", L"Close widget", L"Cerrar widget", L"Fermer le widget", L"Widget schließen", L"Chiudi widget" },
    { L"Clique para abrir", L"Click to open", L"Haz clic para abrir", L"Cliquer pour ouvrir", L"Zum Öffnen klicken", L"Fai clic per aprire" },
    { L"Tocar uma playlist recente", L"Play a recent playlist", L"Reproducir una lista reciente", L"Lire une playlist récente", L"Letzte Playlist abspielen", L"Riproduci una playlist recente" },
    { L"Ordem aleatória inteligente (Premium)", L"Smart Shuffle (Premium)", L"Modo aleatorio inteligente (Premium)", L"Lecture aléatoire intelligente (Premium)", L"Smart Shuffle (Premium)", L"Smart Shuffle (Premium)" },
    { L"Mixagem entre as músicas (Premium)", L"Mix between songs (Premium)", L"Mezcla entre canciones (Premium)", L"Mixer les titres (Premium)", L"Songs mixen (Premium)", L"Mixa i brani (Premium)" },
    { L"Abrindo playlist…", L"Opening playlist…", L"Abriendo lista…", L"Ouverture…", L"Wird geöffnet…", L"Apertura playlist…" },
    { L"Buscando playlists…", L"Finding playlists…", L"Buscando listas…", L"Recherche…", L"Playlists suchen…", L"Ricerca playlist…" },
    { L"O Spotify não respondeu", L"Spotify didn't respond", L"Spotify no respondió", L"Spotify ne répond pas", L"Spotify antwortet nicht", L"Spotify non risponde" },
    { L"Abrir ou minimizar o Spotify", L"Open or minimize Spotify", L"Abrir o minimizar Spotify", L"Ouvrir ou réduire Spotify", L"Spotify öffnen oder minimieren", L"Apri o riduci a icona Spotify" },
    { L"Voltar música", L"Previous song", L"Canción anterior", L"Titre précédent", L"Vorheriger Song", L"Brano precedente" },
    { L"Tocar ou pausar", L"Play or pause", L"Reproducir o pausar", L"Lire ou mettre en pause", L"Wiedergabe oder Pause", L"Riproduci o metti in pausa" },
    { L"Passar música", L"Next song", L"Canción siguiente", L"Titre suivant", L"Nächster Song", L"Brano successivo" },
    { L"Diminuir volume", L"Volume down", L"Bajar volumen", L"Baisser le volume", L"Leiser", L"Abbassa il volume" },
    { L"Aumentar volume", L"Volume up", L"Subir volumen", L"Augmenter le volume", L"Lauter", L"Alza il volume" },
    { L"Últimas playlists (ou Shift + clique)", L"Recent playlists (or Shift + click)", L"Listas recientes (o Mayús + clic)", L"Playlists récentes (ou Maj + clic)", L"Letzte Playlists (oder Umschalt + Klick)", L"Playlist recenti (o Maiusc + clic)" },
};
static const wchar_t* Tx(int t) { return TEXTOS[t][idioma]; }

static void EscolherIdioma()
{
    wchar_t c[16] = L""; DWORD n = sizeof c; // HKCU\Software\Batuque, "Idioma" = pt, en... forca um idioma
    if (RegGetValueW(HKEY_CURRENT_USER, L"Software\\Batuque", L"Idioma", RRF_RT_REG_SZ, nullptr, c, &n) != ERROR_SUCCESS)
        LCIDToLocaleName(MAKELCID(GetUserDefaultUILanguage(), SORT_DEFAULT), c, 16, 0);
    const wchar_t* siglas[] = { L"pt", L"en", L"es", L"fr", L"de", L"it" };
    for (int i = 0; i < IDIOMAS; i++) if (!_wcsnicmp(c, siglas[i], 2)) idioma = i;
}

// Nomes tirados dos arquivos de traducao do proprio Spotify ({0} = nome da playlist).
enum NomeSp { S_TOCAR, S_PAUSAR, S_ATIVAR, S_ATIVAR_INT, S_DESATIVAR, S_DESATIVAR_INT, S_MIX, S_FIXADO, S_TIPO, S_TOTAL };
static const wchar_t* SPOTIFY[S_TOTAL][IDIOMAS] = {
    { L"Tocar {0}", L"Play {0}", L"Reproducir {0}", L"Lire : {0}", L"{0} wiedergeben", L"Riproduci {0}" },
    { L"Pausar {0}", L"Pause {0}", L"Pausar {0}", L"Mettre en pause : {0}", L"{0} pausieren", L"Metti in pausa {0}" },
    { L"Ativar a ordem aleatória para {0}", L"Enable Shuffle for {0}", L"Habilitar la reproducción aleatoria en {0}", L"Activer la lecture aléatoire pour {0}", L"Shuffle für „{0}“ aktivieren", L"Abilita la riproduzione casuale per {0}" },
    { L"Ativar a ordem aleatória inteligente para {0}", L"Enable Smart Shuffle for {0}", L"Habilitar el Modo aleatorio inteligente en {0}", L"Activer la lecture aléatoire intelligente pour {0}", L"Smart Shuffle für „{0}“ aktivieren", L"Abilita Smart Shuffle per {0}" },
    { L"Desativar a ordem aleatória para {0}", L"Disable Shuffle for {0}", L"Deshabilitar la reproducción aleatoria en {0}", L"Désactiver la lecture aléatoire pour {0}", L"Shuffle für „{0}“ deaktivieren", L"Disabilita la riproduzione casuale per {0}" },
    { L"Desativar a ordem aleatória inteligente para {0}", L"Disable Smart Shuffle for {0}", L"Deshabilitar el Modo aleatorio inteligente en {0}", L"Désactiver la lecture aléatoire intelligente pour {0}", L"Smart Shuffle für „{0}“ deaktivieren", L"Disabilita Smart Shuffle per {0}" },
    { L"Mixar", L"Mix", L"Mezcla", L"Mixer", L"Mixen", L"Mixa" },
    { L"Fixado", L"Pinned", L"Fijada", L"Épinglé", L"Angeheftet", L"In evidenza" },
    { L"Playlist", L"Playlist", L"Lista", L"Playlist", L"Playlist", L"Playlist" },
};

// Compara ignorando espacos especiais (o frances usa espaco inseparavel antes de ":").
static std::wstring Normal(std::wstring s) { for (auto& c : s) if (c == 0xA0 || c == 0x202F) c = L' '; return s; }
static std::wstring NomeBotao(int s, int i, std::wstring const& lista)
{
    std::wstring m = SPOTIFY[s][i];
    size_t p = m.find(L"{0}");
    return Normal(p == std::wstring::npos ? m : m.replace(p, 3, lista));
}
