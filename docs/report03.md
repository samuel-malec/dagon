# Priebežná správa k tretiemu bloku projektu

## Vypracoval: Samuel Malec

Nasledujúci dokument reprezentuje priebežnú správu k tretiemu bloku projektu: Vývoj prekladačov pre jazyk Cthulhu (MUNI/33/0029/2026).

Zdrojový kód spolu s testami je verejne dostupný na https://github.com/samuel-malec/dagon pod tagom s názvom "blok-3".

Keďže do tejto doby sa testovanie `ct2qjs` spoliehalo na ručne napísaný QuickJS bajtkód, bolo náročné vytvárať a
overovať nové testy.
Taktiež, dlhodobým cieľom projektu je využitie Cthulhu na statickú analýzu JavaScript programov.
Tieto dôvody nás viedli k implementácií funkcionality nad rámec zadania projektu, a to konkrétne k implementácií
prekladača podmnožiny JavaScript-u do Cthulhu.

## Postup práce

### Pamäťový model a slovníky

V treťom bloku som rozšíril `ct2qjs` o pamäťový model. Objekt aj pole reprezentuje jedna hodnota typu `jsvalue`,
s ktorou pracujú štyri nové operácie: `cons_obj` a `cons_arr` vytvoria prázdny objekt alebo pole, `get` prečíta a
`set` zapíše hodnotu pod daným kľúčom. Kľúčom môže byť číslo alebo reťazec, takže objekty zároveň plnia úlohu
slovníkov zo zadania projektu. Operácia `set` vracia upravený objekt ako svoj výstup, čím zostáva zachované
lineárne použitie hodnôt. Reťazcové literály sú uložené v spoločnej tabuľke na začiatku programu a inštrukcie sa
na ne odkazujú indexom.

### Funkcie, volania a rekurzia

Funkcia v jazyku JavaScript zodpovedá štruktúre s funkciou `run`, ktorej vstupy sú parametre funkcie. Volanie sa skladá
z dvoch krokov: program najprv získa odkaz na funkciu a potom ju operáciou `call` zavolá s argumentmi. Rekurzia
nepotrebuje osobitnú podporu, pretože funkcia môže získať odkaz aj na samu seba.

Vetvy podmienok a telá cyklov často menia viac premenných naraz, funkcia v QuickJS však vracia jedinú hodnotu. Preklad
v `js2ct` som preto rozdelil na dve úrovne. V reprezentácii `hicthu` môže mať funkcia viac výstupov. Následný prechod do
`locthu` ich zabalí do jedného poľa a po návrate z volania znova rozbalí. Do súboru `.ct` sa zapisuje `locthu`.

Do `ct2qjs` som doplnil kontrolu, či počet vstupov a výstupov inštrukcie zodpovedá signatúre danej operácie.

### Optimalizácia koncových volaní

Cthulhu nemá skoky, cyklus je preto zapísaný ako funkcia, ktorá na konci svojho tela volá samu seba. Pri priamočiarom
preklade by každá iterácia spotrebovala časť zásobníka a program by už rádovo po stovke iterácií skončil chybou.
Inštrukcia `tail_call` v QuickJS tento problém nerieši, pretože aj pri nej interpret rekurzívne volá sám seba.

V `ct2qjs` som preto implementoval rozpoznávanie funkcií, ktoré si na konci vyberajú medzi dvoma pokračovaniami, pričom
práve jedno z nich znova volá pôvodnú funkciu. Takúto dvojicu funkcií prekladač spojí do jednej a koncové volanie
nahradí skokom. Tento tvar majú všetky cykly generované prekladačom `js2ct` aj rekurzívne funkcie s jedným koncovým
volaním. Overil som, že cyklus s 1 000 000 iterácií aj rekurzia s hĺbkou 1 000 000 prebehnú bez pretečenia zásobníka.

Optimalizácia zatiaľ nepokrýva funkcie s viacerými rôznymi koncovými volaniami ani vzájomnú rekurziu. Tie sa preložia
správne, ale ich hĺbka je obmedzená veľkosťou zásobníka.

### Podmnožina JavaScriptu v `js2ct`

Novú funkcionalitu testujeme na programoch v JavaScripte. V `js2ct` sme implementovali:

- Číselné, boolovské, reťazcové literály
- Základné aritmetické, porovnávacie, logické, bitové operácie
- Lokálne premenné (zatiaľ iba let bindingy)
- If príkazy
- Cykly
- Funkcie
- Objekty, polia, reťazce

## Testovanie

- `ct2qjs` pokrýva 13 programov v `test/ct2qjs/demo`, ktoré overujú svoj výsledok pomocou `assert`,
- lexikálnu a syntaktickú analýzu `ct2qjs` pokrýva 20 testov v `test/ct2qjs/lexer` a `test/ct2qjs/parser`, vrátane
  neplatných vstupov,
- celý reťazec `js2ct` → `ct2qjs` pokrýva 30 programov v `test/js2ct/e2e`,
- lexikálnu a syntaktickú analýzu `js2ct` pokrýva 35 testov v `test/js2ct/lexer` a `test/js2ct/parser`.

Všetky testy sa spúšťajú automaticky skriptmi v adresári `test` a na konci tretieho bloku všetky prešli. Počty
zodpovedajú stavu repozitára v revízii `98a9740`.
