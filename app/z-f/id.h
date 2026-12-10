// [z]f — chi è l'app: versione, nome con cui le sue finestre si riconoscono, registro.
// Incluso per primo da z-f.cpp, prima di core/base.h (che usa ZF_LOG_NAME): niente tipi di Windows.

#define ZF_VERSION L"1.0.0-beta.13" // versione (SemVer) mostrata in fondo alle opzioni
// Il nome con cui le finestre di [z]f si riconoscono tra loro: classe della finestra, mutex,
// messaggi tra finestre, cartella in %APPDATA% e in %TEMP%. La build di prova (ZF_DEV) ha il suo,
// così le finestre di prova non parlano con quelle di chi usa [z]f né ne toccano i file.
// Restano in comune: build\z-f-log.txt, la memoria condivisa dei dialoghi Apri e Salva (una sola
// finestra li fa saltare, filedlg.cpp) e il registro di "[z]f al posto di Explorer", che la build
// di prova legge ma non scrive (kDefaultLocked, integration.cpp)
#ifdef ZF_DEV
#define ZF_ID L"z-f-dev"
#else
#define ZF_ID L"z-f"
#endif
// Il registro dei rallentamenti (core/base.h), accanto all'exe: uno per le due build
#define ZF_LOG_NAME L"z-f-log.txt"
