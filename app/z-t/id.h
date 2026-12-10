// [z]t — chi è l'app: versione, nome con cui le sue finestre si riconoscono, registro.
// Incluso per primo da z-t.cpp, prima di core/base.h (che usa ZF_LOG_NAME e ZF_NAME): niente tipi di Windows.

#define ZF_VERSION L"0.1.0" // versione (SemVer): [z]t non è ancora uscito
#define ZF_NAME L"[z]t"  // il nome nei testi del motore
#define ZF_FILE L"z-t"   // il nome nei file: l'exe di una Release (z-t-0.1.0.exe)
// Dove escono le versioni (core/update.cpp, D-013 e D-014): il repository della suite, le Release di
// [z]t col prefisso del tag z-t-v. Non ce n'è ancora nessuna: l'aggiornamento non parte (main.cpp)
#define ZF_REPO L"Zyruel/-z-"
#define ZF_TAG L"z-t-v"
#define ZF_TAG_OLD L"z-t-v"
#define ZF_TAG_RELEASE ZF_TAG
// Il nome con cui le finestre di [z]t si riconoscono: classe della finestra, mutex, cartella in
// %APPDATA%. La build di prova (ZF_DEV) ha il suo, così non tocca i file di chi usa [z]t
#ifdef ZF_DEV
#define ZF_ID L"z-t-dev"
#else
#define ZF_ID L"z-t"
#endif
// Il registro dei rallentamenti (core/base.h), accanto all'exe: uno per le due build
#define ZF_LOG_NAME L"z-t-log.txt"
