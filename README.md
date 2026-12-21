# NextTerm za ZX Spectrum Next

**NextTerm** is a ZX Spectrum Next BBS terminal for the built-in ESP Wi-Fi module. It provides an 80-column ANSI/CP437 display, editable phonebook, direct AT terminal, XMODEM and ZMODEM transfers, and a 512 KB text buffer with TXT export and scrollback.

[Download NextTerm.nex](NextTerm.nex?raw=true) and launch it from the NextZXOS browser. Press **W** to configure Wi-Fi, **C** to connect, or **P** to open the phonebook. Press **EXTEND** (left of SPACE) or **CAPS SHIFT + 9** for Escape.

NextTerm je BBS terminal za ZX Spectrum Next s ugrađenim ESP Wi-Fi modulom. Program se pokreće iz NextZXOS-a kao obična NEX datoteka.

## Pokretanje

1. Kopirajte `NextTerm.nex` u direktorij na SD kartici.
2. U NextZXOS pregledniku označite datoteku i pritisnite ENTER. Možete upotrijebiti i naredbu `.nexload NextTerm.nex`.
3. Ako ESP još nije spojen na Wi-Fi, odaberite **W** (Configure Wi-Fi), unesite SSID i lozinku.
4. Odaberite **C** za izravni spoj ili **P** za telefonski imenik. Unesite naziv hosta (npr. bbs.example.org) ili IP adresu, port i način rada. Telnet je zadani način; Raw omogućuje izravan TCP za poslužitelje koji ne koriste Telnet.

Potreban je Next core 3.1.5 ili noviji za hardverske dodatne tipke. ESP mora imati AT firmware i UART postavljen na 115200 baud, 8N1. Program koristi UART 0 (ESP), AT naredbe i standardni TCP način rada. Kada udaljeni host prekine vezu, program prikazuje OFFLINE i novi se spoj uspostavlja samo ručno. Wi-Fi podaci šalju se samo ESP modulu; lozinka se ne sprema u imenik.

## Tipkovnica

| Tipka | Funkcija |
|---|---|
| EDIT ili CAPS SHIFT + 1 | Online izbornik |
| DELETE ili CAPS SHIFT + 0 | Backspace, ASCII 8 |
| . , ; " | Točka, zarez, točka-zarez, navodnik |
| Strelice | ANSI sekvence za kretanje; u povijesti pomak za jedan redak |
| TRUE VIDEO / Page Up | Otvori povijest i pomakni stranicu gore |
| INV VIDEO / Page Down | Povijest, pomak stranice dolje |
| ENTER | CR |
| CAPS SHIFT | Veliko slovo |
| CAPS LOCK | Promjena velikih/malih slova |
| SYMBOL SHIFT | Simboli Spectrum tipkovnice |
| CAPS SHIFT + SYMBOL SHIFT + slovo | Ctrl-A do Ctrl-Z |
| EXTEND (lijevo od SPACE) ili CAPS SHIFT + 9 | ESC (ASCII 27) |
| BREAK | Ctrl-C u terminalu, prekid izbornika ili prijenosa |

U online izborniku možete uključiti lokalni echo, otvoriti izbornik za prijenos ili prekinuti vezu. Povratak u terminal čuva prethodni sadržaj i položaj kursora.

## Direktni ESP / AT terminal

U glavnom izborniku pritisnite **A**. Ovaj način spaja tipkovnicu i
terminal izravno na ESP UART pri 115200 baud (8N1), bez Telnet
pregovaranja. Ručno pošaljite AT naredbe, primjerice `AT`, `ATE0`,
`AT+GMR` ili `AT+CIPSTATUS`. ENTER šalje CR+LF, a odgovori ESP-a
prikazuju se na zaslonu. CAPS LOCK omogućuje unos velikih slova.

- **BREAK** šalje escape sekvencu `+++` uz zaštitne pauze od najmanje
  jedne sekunde prije i poslije, za izlazak iz transparentnog načina.
- **EDIT**, zatim **E**, uključuje ili isključuje lokalni echo. Ako ESP
  već prikazuje upisane znakove (ATE1), isključite lokalni echo.
- **EDIT**, zatim **F**, otvara izbornik prijenosa datoteka ako je ESP
  ručno spojen u transparentnom TCP načinu.
- **EDIT**, zatim **Q**, vraća u glavni izbornik. Ovaj izlaz ne šalje
  naredbe modulu; ako je potrebno, prije izlaza ručno prekinite vezu.

U JNEXT emulatoru potvrđen je unos naredbi ATE0, AT i AT+GMR s ispravnim odgovorima ESP-a te povratak iz direktnog terminala u glavni izbornik.

## Telefonski imenik

Imenik podržava do 24 konfiguracije s nazivom, adresom, portom i izborom Telnet/Raw. Koristite **A** za dodavanje, **E** za uređivanje, **D** za brisanje, **C** za spajanje. Za uređivanje odaberite broj stavke. Polja se prikazuju s postojećim vrijednostima; DELETE omogućuje promjenu, ENTER potvrđuje polje, a BREAK prekida uređivanje.

Podaci se spremaju na SD karticu u `NEXTTERM.DIR` u trenutnom direktoriju programa. `NEXTTERM.BAK` čuva prethodnu verziju. Ako spremanje zakaže, stavka ostaje u prethodnom stanju.

## Prijenos datoteka

Prvo na udaljenom BBS-u pripremite odgovarajući prijenos. Pritisnite EDIT i odaberite **F**.

- **1** XMODEM download. Podržava 128 i 1024-bajtne blokove, CRC-16 te checksum.
- **2** XMODEM upload (128-bajtni blokovi).
- **3** XMODEM-1K upload (1024-bajtni blokovi uz CRC).
- **4** ZMODEM download (uključujući više datoteka). Standardni ZMODEM početni slijed automatski aktivira download i iz terminala.
- **5** ZMODEM upload. Unesite naziv datoteke s SD kartice.

XMODEM zahtijeva ručni naziv izlazne datoteke. Završni XMODEM blok može sadržavati popunu 0x1A jer protokol ne prenosi izvornu duljinu. ZMODEM prenosi naziv i duljinu datoteke, provjerava CRC-16 ili CRC-32 pri preuzimanju te podržava ponovni zahtjev za pozicijom tijekom istog prijenosa. Upload koristi kompatibilni CRC-16 okvir.

Nove datoteke se stvaraju bez prepisivanja postojećih. Prekinuti prijenosi uklanjaju nepotpunu datoteku. ZMODEM download prihvaća obične nazive datoteka bez staza i udaljenih naredbi.

## Tekstualni buffer i statusni redak

Buffer od **512 KiB (524.288 bajta)** automatski sprema primljeni
tekst i vidljivi lokalni echo, čim se pojave u terminalu. ANSI
upravljačke sekvence se izostavljaju; CP437 znakovi i CR+LF prijelomi
redaka ostaju u tekstu. Kada se buffer ispuni, novi sadržaj zamjenjuje
najstarije bajtove. Buffer ostaje dostupan između veza dok program radi.

Opcije **H**, **S** i **X** dostupne su u glavnom izborniku i izborniku EDIT
tijekom veze:

- **H** pregled tekstualne povijesti (prijem se nastavlja u pozadini).
- **S** spremanje trenutnog sadržaja na SD karticu u datoteku `.TXT`.
  Ako ekstenziju izostavite, dodaje se `.txt`. Postojeća datoteka se čuva.
- **X** brisanje buffera uz potvrdu; sljedeći primljeni tekst odmah se ponovno sprema.

**TRUE VIDEO / Page Up** i **INV VIDEO / Page Down** pomiču povijest za
stranicu. U prikazu povijesti strelice gore/dolje pomiču jedan redak, a
EDIT, ESC, BREAK ili ENTER vraćaju na tekući zaslon.

Donji statusni redak prikazuje CONNECTED/OFFLINE, adresu spojenog hosta uz CONNECTED (i za ručni AT+CIPSTART), trajanje veze, veličinu spremljenog teksta u KB s dvije decimale (maksimalno 512 KB), oznaku HISTORY tijekom pregleda
te vrijeme iz NextZXOS RTC-a. Timer veze i sat osvježavaju sekunde pomoću sistemskih okvira (50/60 Hz), a sat se usklađuje s RTC-om. Dulji hostovi skraćuju se oznakom ~ da bi svi podaci ostali vidljivi. Bez dostupnog RTC-a sat prikazuje --:--:--. Izravni AT način prepoznaje
obavijesti CONNECT i CLOSED koje šalje ESP.

## ANSI prikaz

Hardverski tilemap koristi 80 × 32 znakova (30 redaka terminala, stalni prazan redak s tankom bijelom linijom i donji statusni redak). Podržane su ANSI/VT100 funkcije za BBS, uključujući:

- standardne i svijetle boje, 256-bojne i RGB SGR sekvence prevedene u 9-bitnu Next paletu;
- podebljanje bojom, zatamnjenje, podcrtavanje znakova, blink, inverziju i skrivanje teksta;
- CP437, okvire, blokove te DEC grafički skup znakova;
- pozicioniranje i spremanje kursora, brisanje, umetanje i uklanjanje znakova/redaka, scroll margine i alternativni zaslon;
- tabulatore, autowrap, insert mode, report status i položaja kursora te Telnet NAWS i terminal type.

Potpuno ANSI brisanje zaslona (`ESC[2J`) automatski vraća kursor na početak zaslona kako bi novi sadržaj BBS-a krenuo od prvog retka, bez scrollanja s dna.

Ograničenja su 128 istodobnih kombinacija boja tinte/papira (uključujući blink), fiksna širina od 80 znakova i lokalni CP437 umjesto Unicode/UTF-8. Kod vrlo velikog broja jedinstvenih kombinacija boja koristi se najbliža dostupna kombinacija. Složene moderne ekstenzije kao što su sixel, miš, OSC clipboard i TLS/SSH nisu implementirane.

## Kompajliranje

Za izgradnju je potreban z88dk 2.4 ili noviji s podrškom za Z80N. Zatim:

```sh
export PATH="/putanja/do/z88dk/bin:$PATH"
export ZCCCFG="/putanja/do/z88dk/lib/config"
make
```

Izlaz je `NextTerm.nex`. Glavni izvorni kod je u `src/`. Program koristi adresu izvršavanja 0x8000, banku 5 za pomoćne podatke, banku 7 za glavni prikaz i hardversku paletu tilemapa. Znakovi se učitavaju iz NEX banke 21 pri pokretanju. Na Nextu s 2 MB, tekstualni buffer od 512 KiB koristi 16K banke 48–79, a prijemni UART buffer od 512 KiB banke 80–111. Na modelu s 1 MB, tekstualni buffer koristi banke 16–47, a UART buffer od 64 KiB banke 12–15. Banka 11 (isključeni Layer 2) služi za primitak TCP podataka tijekom AT slanja.

## Izvori tehničkih podataka

- [ZX Spectrum Next User Manual](https://explorer.specnext.dev/documentation/manual/rev3/chapter/22)
- [SpecNext Wiki – tilemap](https://wiki.specnext.dev/Tilemap)
- [ESP-AT – TCP/IP AT naredbe](https://docs.espressif.com/projects/esp-at/en/release-v2.3.0.0_esp32c3/AT_Command_Examples/TCP-IP_AT_Examples.html)
- [ZMODEM specifikacija](https://github.com/mtatton/zmodem_docs/blob/master/synchro/zmodem.txt)
- [font8x8, public domain](https://github.com/dhepper/font8x8), Daniel Hepper, Marcel Sondaar i IBM VGA font.

## Provjere ove verzije

- z88dk 2.4 uspješno generira NEX V1.1 s ulaznom adresom 0x8000 i tri učitane 16K banke, uključujući bitmap font.
- U JNEXT 1.5.19 provjeren je stvarni zaslon NEX programa, unos znakova . , ; " i DELETE/Backspace, Wi-Fi join preko emuliranog ESP modula te dodavanje, čitanje i brisanje stavke imenika uz zapis na emulirani esxDOS.
- Izvorni ANSI parser provjeren je za kursor, SGR boje, umetanje i brisanje, wrap, scroll područje i alternativni zaslon.
- XMODEM, XMODEM-1K i ZMODEM provjereni su u oba smjera prema lrzsz 0.12.20 preko host testnog sučelja. ZMODEM download je dodatno provjeren s oba CRC formata i s više datoteka.

Preostaje provjera stvarnog TCP spajanja, tipkovnice i prijenosa na fizičkom ZX Spectrum Nextu s njegovom verzijom ESP firmwarea.

U JNEXT emulatoru poslano je 273.000 bajtova pri 115200 baud. Spremljena datoteka od 262.144 bajta odgovara najnovijem sadržaju bajt po bajt, bez gubitka UART podataka. Provjereni su i pregled povijesti, brisanje buffera s nastavkom automatskog spremanja te RTC i status konekcije.

Verzija s bufferom od 512 KiB provjerena je punjenjem sa 557.600 bajtova i spremanjem posljednjih 524.288 bajtova. Datoteke iz oba rasporeda memorijskih banaka (1 MB i 2 MB Next) podudaraju se bajt po bajt. Provjereni su i normalan TCP prijem u +IPD paketima, prijelaz u OFFLINE nakon CLOSED i prikaz svih 24 retka Retrocampus BBS-a.

## Zvučni BEL

Primljeni ANSI BEL (ASCII 7, Ctrl-G) reproducira kratak AY ton oko 1 kHz.
Hardverska zvučna ovojnica automatski stišava ton, pa prijem i prikaz
nastavljaju raditi dok se reproducira. BEL na kraju OSC sekvence služi
kao završetak naredbe. U JNEXT emulatoru izmjeren je AY ton od 996 Hz koji se automatski stišava, uz ispravan prikaz svih 24 retka Retrocampus izbornika i bez UART overflow greške.

## Ispravak prikaza Retrocampus BBS-a

Ako se na `bbs.retrocampus.com` pojave fragmenti ANSI naredbi, pomaknuti okviri ili nedostajuća slova, koristite ažurirani `NextTerm.nex`. Program redovito prazni UART FIFO u prijemni međuspremnik u RAM-u (512 KiB na 2 MB modelu, 64 KiB na 1 MB modelu), uključujući operacije brisanja i pomicanja tilemapa. Brisanje zaslona koristi Z80 blokovski prijenos, a promjena banke koristi Z80N NEXTREG instrukciju.

Za Retrocampus unesite `bbs.retrocampus.com`, port 23, način Telnet, pa na BBS-u izaberite 6 (DOS CP437 s echo) ili 7 (bez echo).

Provjera je izvršena snimanjem javnog ANSI/CP437 izbornika Retrocampus BBS-a i slanjem istog niza šest puta zaredom kroz emulirani UART na 115200 baud. Svih 24 retka završnog zaslona podudaraju se bajt po bajt s izvornim tekstom; RX overflow nije zabilježen. Provjereno je i Wi-Fi spajanje nove NEX verzije u JNEXT emulatoru. Upravljani TCP spojevi koriste normalan AT način (AT+CIPMODE=0) s +IPD prijemom i AT+CIPSEND slanjem. Time se izbjegava automatsko ponovno spajanje koje ESP firmware izvodi u transparentnom načinu. Direktni AT terminal i dalje omogućuje ručne AT naredbe.
