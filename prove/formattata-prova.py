# [z]f — cartella di prova per l'anteprima formattata (JSON, XML e Markdown): file finti, piccoli e
# grandi, validi, sbagliati e tagliati a 256 KB. Per le misure: json_10k, json_252k, xml_10k, xml_252k,
# md_10k, md_252k, md_tabelle_252k, md_tabelle_larghe_252k; i testi fatti apposta md_link_aperti,
# md_titoli_aperti, md_parentesi, md_link_dentro.
# Uso:  python -I prove\formattata-prova.py <cartella>
import os, sys
sys.stdout.reconfigure(encoding="utf-8")   # la console di Windows non è UTF-8, e -I ignora PYTHONUTF8

root = sys.argv[1]
os.makedirs(root, exist_ok=True)

def w(name, text):
    with open(os.path.join(root, name), 'wb') as f:
        f.write(text.encode('utf-8'))

def fill(make, target):
    """Concatena make(i) finché il testo arriva a target caratteri."""
    out, n, i = [], 0, 0
    while n < target:
        s = make(i)
        out.append(s)
        n += len(s)
        i += 1
    return ''.join(out)

# --- JSON -------------------------------------------------------------------------------------
def json_item(i, ind='    '):
    return (f'{ind}{{\n{ind}    "id": {i},\n{ind}    "nome": "voce àèì {i}",\n{ind}    "attivo": {"true" if i % 2 else "false"},\n'
            f'{ind}    "padre": null,\n{ind}    "peso": {i * 1.5},\n{ind}    "etichette": ["a", "b", "c"],\n'
            f'{ind}    "posizione": {{\n{ind}        "x": {i % 100},\n{ind}        "y": -{i % 37}\n{ind}    }}\n{ind}}}')

def json_doc(target):
    items = fill(lambda i: json_item(i) + ',\n', target)
    return '{\n  "versione": "1.0",\n  "voci": [\n' + items.rstrip(',\n') + '\n  ]\n}\n'

w('json_10k.json', json_doc(10_000))
w('json_252k.json', json_doc(252_000))
w('json_oltre_256k.json', json_doc(300_000))           # tagliato: gli ultimi nodi non si chiudono
w('json_minimizzato.json', '{"voci":[' + ','.join('{"id":%d,"v":[1,2,3]}' % i for i in range(4000)) + ']}')
w('jsonc_commenti.jsonc', '// impostazioni\n{\n  /* blocco\n     su più righe */\n  "a": 1, // fine riga\n'
  '  "b": [\n    1,\n    2,\n  ],\n  "c": { "d": "x\\"y", },\n}\n')
w('json_non_valido.json', '{\n  "a": [1, 2,\n  "b": parola_sbagliata,\n  "c": { "d": "senza fine\n}\n')
w('json_dentro.txt', '{\n  "resta": "testo semplice"\n}\n')

# --- XML --------------------------------------------------------------------------------------
def xml_item(i):
    return (f'  <voce id="{i}" attiva="{"sì" if i % 2 else "no"}">\n'
            f'    <nome>Voce àèì {i} &amp; altro</nome>\n'
            f'    <!-- commento {i} -->\n'
            f'    <posizione x="{i % 100}" y=\'{i % 37}\'/>\n'
            f'    <note>\n      Testo su più righe,\n      con &lt;segni&gt; e &#169;.\n    </note>\n'
            f'  </voce>\n')

def xml_doc(target):
    head = '<?xml version="1.0" encoding="utf-8"?>\n<elenco xmlns:x="urn:prova">\n'
    return head + fill(xml_item, target - len(head)) + '</elenco>\n'

w('xml_10k.xml', xml_doc(10_000))
w('xml_252k.xml', xml_doc(252_000))
w('xml_oltre_256k.xml', xml_doc(300_000))               # tagliato: gli elementi aperti non diventano nodi
w('xml_minimizzato.xml', '<r>' + ''.join('<v i="%d"><a>x</a></v>' % i for i in range(4000)) + '</r>')  # una riga: niente nodi

w('xml_tutto.xml', '''<?xml version="1.0" encoding="utf-8"?>
<?xml-stylesheet href="stile.xsl" type="text/xsl"?>
<!DOCTYPE nota [
  <!ELEMENT nota (a, b)>
]>
<!-- commento
     su più righe -->
<nota xmlns="urn:a" xmlns:b="urn:b"
      lingua="it"
      versione='2'>
  <a>Testo &amp; entità &#x263A; &sconosciuta; & da sola</a>
  <b:figlio attr="valore
su più righe"/>
  <codice><![CDATA[
    if (a < b && c > d) { return "<non è un tag>"; }
  ]]></codice>
  <misto>prima <em>in mezzo</em> dopo
    e ancora</misto>
  <vuoto></vuoto>
  <unariga>niente nodo</unariga><dopo>
    il nodo di questa riga è "dopo"
  </dopo>
  <a><b>
    due elementi sulla stessa riga: il nodo è il primo
  </b></a>
</nota>
''')

w('xml_non_valido.xml', '''<radice>
  <aperto>
    <dentro>mai chiuso
  </aperto>
  </orfano>
  <x attr="senza fine>
  <y>dopo la virgoletta mancante</y>
  a < b e c > d nel testo
  <z>
''')

w('progetto.csproj', '''<Project Sdk="Microsoft.NET.Sdk">
  <PropertyGroup>
    <OutputType>Exe</OutputType>
    <TargetFramework>net8.0</TargetFramework>
  </PropertyGroup>
  <ItemGroup Condition="'$(Configuration)'=='Debug'">
    <PackageReference Include="Esempio" Version="1.2.3" />
  </ItemGroup>
</Project>
''')
w('finestra.xaml', '''<Window x:Class="Prova.Finestra"
        xmlns="http://schemas.microsoft.com/winfx/2006/xaml/presentation"
        xmlns:x="http://schemas.microsoft.com/winfx/2006/xaml"
        Title="Prova" Height="350" Width="525">
    <Grid>
        <TextBlock Text="{Binding Nome}" Margin="8"/>
    </Grid>
</Window>
''')
w('disegno.svg', '''<svg xmlns="http://www.w3.org/2000/svg" width="100" height="100"
     viewBox="0 0 100 100">
  <path d="M 10 10
           L 90 10
           L 50 90 Z"
        fill="#3a8ed0"/>
  <circle cx="50" cy="50" r="20"/>
</svg>
''')
w('web.config', '''<?xml version="1.0"?>
<configuration>
  <appSettings>
    <add key="chiave" value="valore"/>
  </appSettings>
</configuration>
''')
w('ini_non_xml.config', '[sezione]\nchiave=valore\n; un .config che non è XML: resta come testo\n')
w('xml_dentro.txt', '<resta>\n  testo semplice\n</resta>\n')

# --- Markdown ---------------------------------------------------------------------------------
w('md_tutto.md', '''---
titolo: Prova
tag: [a, b]
---
# Titolo di livello 1 #
Un paragrafo con **grassetto**, *corsivo*, ***tutti e due***, __grassetto__ e _corsivo_,
~~barrato~~, `codice in linea` e ``codice con ` dentro``. Un nome_con_trattini_bassi resta com'è,
come 2 * 3 * 4 e un \\*asterisco\\* scritto con la barra.
Due spazi alla fine vanno a capo:\x20\x20
questa è la riga dopo, e anche con la barra:\\
questa.

Titolo sottolineato
===================

Sottotitolo sottolineato
------------------------

## Link e immagini ##

Un [link](https://esempio.it "con titolo"), un [riferimento][rif], un [rif] da solo, un
<https://esempio.it/automatico>, un indirizzo https://esempio.it/percorso_(1). e www.esempio.it.
Un badge: [![Compilazione](https://img.esempio.it/badge.svg)](https://esempio.it/ci) e
un'immagine senza testo ![](immagini/foto.png) e una con testo ![Una foto](foto.jpg).
Nota a piè di pagina[^1] e una [parentesi] che non è un link.

[rif]: https://esempio.it/riferimento
[^1]: Il testo della nota si legge.

### Elenchi

- primo
- secondo con **grassetto**
  che continua nella riga dopo
  - dentro, secondo livello
    - terzo livello
- terzo

  con un paragrafo dopo una riga vuota
* altro segno
+ e un altro

1. uno
2. due
10) dieci con la parentesi

- [ ] da fare
- [x] fatto

> Una citazione
> su due righe, con *corsivo*
continua pigra.
>
> > dentro un'altra
>
> - un elenco nella citazione

#### Codice

```cpp
int main() {
    return 0; // **non** è grassetto
}
```

    codice rientrato
        con il suo rientro

    dopo una riga vuota

~~~
recinzione con le tilde
~~~

***
- - -
___

| Nome | Valore |
|------|:------:|
| a    | 1      |
| b    | 2      |

<details>
<summary>HTML</summary>
resta testo
</details>

<img src="logo.png" width="100">

Un paragrafo con <kbd>Ctrl</kbd>+<kbd>C</kbd> in linea.
##### Livello 5
###### Livello 6
####### non è un titolo
#senza spazio non è un titolo
''')

def md_section(i):
    return (f'## Sezione {i}\n\nUn paragrafo con **grassetto {i}**, *corsivo*, `codice` e un '
            f'[link](https://esempio.it/{i}) che va avanti\nsu due righe con àèì.\n\n'
            f'- voce uno\n- voce due con `x`\n  - dentro\n\n'
            f'> citazione {i}\n\n```\nblocco {i}\n  rientrato\n```\n\n')

w('md_10k.md', '# Documento\n\n' + fill(md_section, 10_000))
w('md_252k.md', '# Documento\n\n' + fill(md_section, 252_000))
w('md_oltre_256k.md', '# Documento\n\n' + fill(md_section, 300_000))   # tagliato: l'ultimo blocco a metà
w('md_segni.md', ('*a _b ' * 20000) + '\n\n' + ('[' * 20000) + '\n\n' + ('`' * 3 + 'x' + '`' * 2) * 5000 + '\n')  # tanti segni senza chiusura
w('markdown_dentro.txt', '# resta\n\ntesto **semplice**\n')
# Selezione e copia del Markdown letto (prompt 006): parole attraverso i segni nascosti, righe unite, a
# capo forzato, codice con righe vuote e tabulazione, linea, elenco, citazione
w('md_selezione.md', 'Una parola spezzata dai segni: un**bel**lo, [col](https://esempio.it)legamento e `co`dice.\n'
  'Questa riga si unisce alla prima con uno spazio.\n\n'
  'Paragrafo con un a capo forzato:\\\nriga dopo.\n\n'
  '```\nprima\n\n\tcon tabulazione\n\n```\n\n'
  '---\n\n'
  '- voce **uno**\n- voce due\n\n'
  '> citazione\n> su due righe\n\nFine.\n')
# Tabelle del Markdown letto: allineamenti, celle che mancano e in più, "\|", stili in linea, testo
# lungo che va a capo, dentro un elenco e una citazione, senza "|" ai lati, una riga senza "|", una
# tabella sbagliata (le celle dell'intestazione non sono quelle della riga | --- |), una molto larga
w('md_tabelle.md', '# Tabelle\n\n'
  '| Nome | Tipo | Dimensione | Centro |\n'
  '|------|:-----|-----------:|:------:|\n'
  '| leggimi.md | Testo | 2 KB | sì |\n'
  '| foto.jpg | Immagine | 1,4 MB | no |\n'
  '| note.txt | Testo con **grassetto**, `codice` e un [link](https://esempio.it) | 12 KB | forse |\n'
  '| manca |\n'
  '| in | più | celle | di | troppo |\n\n'
  'Paragrafo tra due tabelle.\n\n'
  'Colonna A | Colonna B\n'
  '--- | ---\n'
  'senza barre ai lati | con \\| una barra e `a\\|b` nel codice\n'
  'riga senza barre\n'
  'attaccata|senza spazi\n\n'
  '| Descrizione lunga | Breve |\n'
  '|---|---|\n'
  '| ' + 'Una cella con tanto testo che nel pannello stretto deve andare a capo sulle parole, ' * 3 + '| x |\n'
  '| corta | ' + 'parolaLunghissimaSenzaSpaziCheNonEntraInNessunaColonna' * 2 + ' |\n\n'
  '- Elenco con una tabella dentro:\n\n'
  '  | a | b |\n'
  '  |---|---|\n'
  '  | 1 | 2 |\n\n'
  '> | Citata | Sì |\n'
  '> |--------|----|\n'
  '> | dentro | la citazione |\n\n'
  '| Non | è una tabella |\n'
  '|-----|\n\n'
  '| ' + ' | '.join(f'Colonna {i}' for i in range(1, 13)) + ' |\n'
  '|' + '---|' * 12 + '\n'
  '| ' + ' | '.join(f'valore {i}' for i in range(1, 13)) + ' |\n\n'
  'Fine.\n')
def md_table(i):
    rows = ''.join(f'| riga {j} | **{i * j}** | testo `{j}` della cella {j} |\n' for j in range(10))
    return f'## Tabella {i}\n\n| Nome | Valore | Note |\n|:-----|------:|:----:|\n{rows}\n'
w('md_tabelle_252k.md', '# Tabelle\n\n' + fill(md_table, 252_000))
# Tabelle più larghe del pannello anche a finestra ingrandita (16 colonne): lo scorrimento di lato,
# per le misure del frame con molte tabelle tagliate a schermo
def md_wide(i):
    head = '| ' + ' | '.join(f'Colonna {c}' for c in range(1, 17)) + ' |\n|' + '---|' * 16 + '\n'
    rows = ''.join('| ' + ' | '.join(f'valore-{i}-{j}-{c}' for c in range(1, 17)) + ' |\n' for j in range(4))
    return f'## Tabella larga {i}\n\n{head}{rows}\n'
w('md_tabelle_larghe_252k.md', '# Tabelle larghe\n\n' + fill(md_wide, 252_000))

# --- Prompt 008 (revisione prima della 1.0.0-beta.10) -----------------------------------------
def wb(name, data):
    with open(os.path.join(root, name), 'wb') as f:
        f.write(data)
# Due file con BOM uniti: il secondo BOM in mezzo al testo non si vede (n. 11)
bom = b'\xef\xbb\xbf'
wb('bom_uniti.txt', bom + 'prima parte: testo semplice\r\nseconda riga\r\n'.encode('utf-8') +
   bom + 'terza riga: dopo il secondo BOM\r\nquarta riga\r\n'.encode('utf-8'))
wb('bom_uniti.md', bom + '# Primo file\r\n\r\nUn paragrafo.\r\n'.encode('utf-8') +
   bom + '# Secondo file\r\n\r\nAltro paragrafo.\r\n'.encode('utf-8'))
# Definizioni dei riferimenti: valgono solo fuori da codice, intestazione YAML e paragrafi (n. 12)
w('md_riferimenti.md', '---\ntitolo: prova\n[yaml]: https://yaml.example\n---\n\n'
  'Link veri: [vero] e [vero][]. Falsi: [codice], [rientro], [yaml], [para].\n\n'
  '```\n[codice]: https://codice.example\n```\n\n'
  '    [rientro]: https://rientro.example\n\n'
  'Un paragrafo che continua\n[para]: https://para.example\n\n'
  '[vero]: https://vero.example\n')
# Blocchi di codice e tabelle larghe: il margine in fondo che resta sopra la vista si disegna (n. 10).
# Codici di 1, 2 o 3 righe: con sezioni alte uguali la rotellina (3 righe per scatto) ritrovava sempre
# lo stesso punto della sezione al bordo alto, e il margine non ci cadeva mai
def md_block(i):
    code = ''.join(f'codice {i} riga {k}\n' for k in range(1, i % 3 + 2))
    s = (f'## Sezione {i}\n\nTesto della sezione {i}, qualche parola per riempire la riga.\n\n'
         f'```\n{code}```\n\n')
    if i % 5 == 0:
        s += ('| ' + ' | '.join(f'colonna_lunghissima_{k}_senza_spazi' for k in range(12)) + ' |\n|' + '---|' * 12 + '\n'
              '| ' + ' | '.join(f'valore_{k}' for k in range(12)) + ' |\n\n')
    return s
w('md_blocchi.md', ''.join(md_block(i) for i in range(40)))
# Stili in linea fatti apposta, prima quadratici (secondi sul thread, n. 13): destinazioni che non si
# chiudono, titoli tra parentesi aperti, parentesi annidate con una definizione, link dentro "[" aperte
n = 60000
w('md_link_aperti.md', '[a](' * n)
w('md_titoli_aperti.md', '[a](u (' * (n // 2))
w('md_parentesi.md', '[d]: https://d.example\n\n' + '[' * n + ']' * n)
w('md_link_dentro.md', '[' * (n // 2) + '[a](b)' * (n // 4))
print('ok:', root)
