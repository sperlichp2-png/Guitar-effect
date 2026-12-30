'use strict';
// Návod v aplikaci. Kapitola: [id, název, podtitul, bloky].
// Blok: 'text' odstavec, ['1',…] kroky, ['-',…] odrážky, ['k',[co,popis],…] slovníček, ['!',text] upozornění, ['>',popisek,akce] tlačítko, ['h',text] mezititulek, ['pedaly'] seznam pedálů z napoveda.js.
// **tučně** jsou názvy tlačítek a vypínačů přesně tak, jak je uživatel vidí.
const NAVOD=[
['Začínáme',[
['start','Začni bez kytary','Dvě minuty, stačí sluchátka',[
 ['1','Zapoj do telefonu drátová sluchátka. Reproduktor telefonu rozdíly mezi aparáty smaže.','Vlevo nahoře klepni na **Zapnout**. Začne hrát nahraná kytara a vpravo nahoře uvidíš **Ukázka**.','V seznamu klepni na jiný zvuk. Hraje pořád tatáž kytara, jen přes jiný aparát a pedály.','Polož prst na knoflík aparátu a táhni nahoru nebo dolů. Zvuk se mění hned.','Klepni na **Pedály** a nášlapným tlačítkem dole na pedálu ho zapni nebo vypni.'],
 ['!','Nic nepokazíš. Jakmile něco změníš, objeví se pod názvem **Vrátit původní**.'],
 'Jinou ukázku vybereš vpravo nahoře klepnutím na **Ukázka**.',
 'Appka se otevře v jazyce telefonu. Češtinu, angličtinu a němčinu přepneš v Nastavení → Jazyk.',
 ['>','Pustit ukázku','demo']]],
['karta','Zapoj kytaru přes UMC202HD','Od rozbalení po první akord',[
 ['h','Co k tomu potřebuješ'],
 ['-','Kartu a USB kabel s koncovkou USB-B, bývá v krabici.','Redukci z USB-C na USB-A (prodává se jako OTG), nebo rovnou kabel z USB-C na USB-B.','Kytarový kabel a drátová sluchátka. Karta má velký sluchátkový otvor 6,3 mm, k malému konektoru je potřeba redukce.'],
 ['h','Nastav kartu, než ji zapojíš'],
 ['k',['LINE / INST','U vstupu s kytarou přepni na INST.'],['PAD','Vypnutý. Zeslabuje vstup, zapni ho jen tehdy, když CLIP svítí i s GAIN úplně vlevo.'],['DIRECT MONITOR','Vypnutý. Jinak přes efekt uslyšíš i čistou kytaru.'],['+48V (vzadu)','Vypnuté. Je jen pro studiové mikrofony.'],['GAIN a PHONES','Obojí úplně vlevo, tedy ztlumené.']],
 ['h','Zapojení'],
 ['1','Propoj kartu s telefonem. Rozsvítí se na ní POWER.','Kytaru zapoj do **INPUT 1**, sluchátka do **PHONES**. Hlasitost na kytaře vytoč naplno.','Appka ohlásí, že vidí USB kartu. Klepni na **Hrát na kytaru**. Když neohlásí nic, klepni vpravo nahoře na **Ukázka** a vyber **Moje kytara**.','Android se zeptá na mikrofon. Povol ho, bez toho nepustí ani zvuk z karty.','Hraj silné akordy a na kartě přidávej **GAIN 1**. SIG má při hraní blikat, CLIP se nesmí rozsvítit ani při nejsilnějším úderu.','V průvodci brnkni na struny, vstup se najde sám. Potom klepni na **Změřit** a šest sekund hraj naplno.','Teprve teď pomalu přidávej **PHONES**.'],
 ['!','Před nasazením sluchátek vždycky stáhni PHONES. Zkreslené zvuky umí být nečekaně hlasité.'],
 ['>','Spustit průvodce','guide'],
 ['h','Když změníš kytaru nebo GAIN'],
 'Pusť průvodce znovu a dej **Změřit**. Aparáty reagují na sílu signálu, takže špatně změřená síla znamená moc nebo málo zkreslení.',
 ['h','Bedny místo sluchátek'],
 'Aktivní studiové bedny zapoj do dvou výstupů vzadu, hlasitost řídí knoflík **OUTPUT**.',
 ['h','Do velkého kytarového aparátu'],
 ['1','V Nastavení → Zvuková karta přepni **Co je na konci kabelu** na **Aparát, zvuk z appky**. Appka vynechá reprobox, protože aparát má vlastní.','Hlasitost na aparátu i **OUTPUT** na kartě stáhni na nulu.','Kytarovým kabelem propoj levý výstup vzadu na kartě s konektorem **RETURN** (FX, efektová smyčka) na aparátu. Hraje pak zvuk z appky a aparát ho jen zesílí.','Nemá RETURN? Zapoj do běžného vstupu, na aparátu nastav čistý kanál a **OUTPUT** přidávej opatrně. Aparát k zvuku přidá svoji barvu.'],
 ['!','Nikdy nepropojuj výstup aparátu pro reproduktor (SPEAKER OUT) se zvukovkou. Zničil bys ji.'],
 ['h','Boss Katana první generace'],
 ['-','**Katana 100** (tvoje) a Head mají vzadu smyčku SEND/RETURN. Zapoj levý výstup karty do **RETURN**. V programu Boss Tone Studio zapni SEND/RETURN, polohu dej **POST REV** a režim **SERIES**.','**Katana 50** smyčku nemá. Zapoj kartu do vstupu **INPUT** a začni s **Aparát, jen pedály**: Katana dělá aparát, appka pedály.','Chceš i na Katana 50 aparáty z appky? Vyber **Aparát, zvuk z appky**, na Kataně typ **ACOUSTIC** nebo **CLEAN**, GAIN nízko, tóny na střed a efekty vypnuté.','Vstup AUX IN na kytaru nepoužívej, bývá tichý a zastřený.'],
 ['h','Před hraním do aparátu'],
 ['-','Zapni v telefonu **Nerušit**, jinak zpráva cinkne do aparátu.','Telefon nabij. Karta si bere proud z něj a zabere jeho konektor.','Když aparát při nabíjení telefonu brumí, nabíječku odpoj.'],
 ['h','Baterie'],
 'Karta si bere proud z telefonu, na jedno nabití počítej asi se 3 až 4 hodinami hraní. Rozbočovač, který zároveň nabíjí telefon, nekupuj, tvůj telefon při něm kartu nejspíš odpojí. Jisté řešení je v **Doporučeném vybavení**.',['>','Otevřít doporučené vybavení','hw']]],
['hw','Doporučené vybavení','Co koupit, za kolik a jak to propojit',[['hw']]],
['aparat','Co je na hlavní obrazovce','Odshora dolů',[
 ['k',['Zapnout','Spustí a zastaví zvuk. Kontrolka svítí, když hraje.'],['vstup a výstup','Síla signálu. Zelená je v pořádku, žlutá silná, červená už je přebuzená.'],['Hraje','Ukázka, nebo Kytara. Klepnutím přepneš.'],['Název a šipky','Předchozí a další zvuk. Funguje i přejetí prstem do strany.'],['Vrátit původní','Ukáže se po změně a vrátí zvuk, jak byl.'],['Sedm knoflíků','Nejdůležitější ovládání zvuku, který právě hraje.'],['Základ, Sloka, Refrén, Sólo','Čtyři varianty jednoho zvuku.'],['Dvě šipky do rohů','Pódium, tedy velká tlačítka na hraní.'],['Seznam zvuků a Pedály','Přepínají spodní část obrazovky.'],['Šipky vedle Uložit','Krok zpět a krok znovu.'],['Uložit','Zesvětlá do zlata, když máš neuložené změny.']]]],
]],
['Zvuk',[
['zvuky','Vyber si zvuk','Seznam, hledání, oblíbené',[
 ['-','Klepnutím v seznamu zvuk hned hraje.','Číslo u kytaristy říká, kolik má zvuků. Klepni na něj a rozbalí se, u každého je napsáno, k jaké písničce patří.','Štítky nad seznamem ho zúží, třeba **Rock**, **Metal** nebo **Čisté**. Dají se posouvat do strany.','Lupa hledá podle kytaristy, stylu, aparátu i pedálu. Zkus „metal“, „Fender“ nebo „chorus“. Najde i písničku, třeba „paradise city“.','Hvězdička přidá zvuk mezi **Oblíbené**.'],
 'Názvy kytaristů říkají, čím se zvuk inspiroval. Ladil jsem je podle jejich vybavení a popisů, ne podle nahrávek. Jak se ke konkrétní nahrávce přiblížit, najdeš v kapitole Kopie barvy.',
 ['>','Otevřít seznam zvuků','list']]],
['knofliky','Dolaď si ho','Co dělá který knoflík',[
 ['-','Táhni prstem nahoru nebo doprava a přidáváš, dolů nebo doleva ubíráš.','Během otáčení vidíš hodnotu a co knoflík dělá.','Dvojklep vrátí knoflík do výchozí polohy.'],
 ['k',['Gain','Zkreslení. Doprostřed znamená přesně tak, jak byl aparát nahraný.'],['Basy','Spodek a hutnost.'],['Středy','Díky nim je kytara slyšet v kapele.'],['Výšky','Jas a ostrost.'],['Ozvěna','Opakování tónu. Úplně vlevo je vypnutá.'],['Dozvuk','Prostor kolem kytary. Úplně vlevo je vypnutý.'],['Hlasitost','Hlasitost tohoto zvuku, zkreslení nemění.']],
 ['h','Postup, který funguje'],
 ['1','Vyber zvuk, který je nejblíž tomu, co chceš.','Nastav Gain. Skoro vždy stačí míň, než se zdá.','Srovnej Basy a Středy, až potom Výšky.','Nakonec přidej Ozvěnu a Dozvuk.'],
 ['h','Když zvuk není ono'],
 ['k',['Duní','Uber Basy. Když to nestačí, zvedni u Reproboxu Dolní řez.'],['Syčí a řeže','Uber Výšky, nebo u Reproboxu sniž Horní řez.'],['Zaniká','Přidej Středy a uber Gain.'],['Rychlé riffy se slévají','Uber Gain a u aparátu přidej Utažení.'],['Je tenký','Uber Výšky a přidej Basy, nebo vyber jiný Reprobox.'],['V pauzách šumí','Zapni Noise gate a přidej Práh.']]]],
['pedaly','Pedály a řetězec','Přidat, zapnout, přesunout, vyladit',[
 'Signál jde po žlutém kabelu od kytary přes pedály, aparát a reprobox až ke sluchátkům.',
 ['k',['Zapnout a vypnout','Klepni na nášlapné tlačítko dole na pedálu.'],['Vyladit','Klepni na horní část pedálu. Pod řetězcem se otevře zblízka.'],['Přidat','Klepni na **Přidat**. Na správné místo se zařadí sám.'],['Přesunout','Pedál podrž a přetáhni. Nebo použij Doleva a Doprava pod ním.'],['Odebrat','Tlačítko pod pedálem. Hned potom ho jde vrátit.'],['Vyměnit aparát','Klepni na aparát a pak na Změnit.']],
 ['h','Na pořadí záleží'],
 ['-','Před aparát patří gate, kompresor, kvákadlo a zkreslení.','Za reprobox patří chorus, delay a reverb.','Delay před zkresleným aparátem zní rozmazaně. Není to chyba, někdo to tak chce.'],
 ['!','Noise gate na tónu neuslyšíš, tiší jen šum v pauzách. U ostatních pedálů ti appka napíše, proč se nic neděje, třeba když mají Podíl na nule.'],
 ['>','Otevřít pedály','board'],['>','Přidat pedál','pal']]],
['red','Red Special a Brian May','Přepínače snímačů a zvuky z písniček',[
 'Blok **Red Special** je první v řetězci zvuků Brian May. Přepočítá zvuk tvé kytary na tři snímače zapojené za sebou, jak je má jeho kytara. Každý jde vypnout a každému jde obrátit fáze.',
 ['1','V **Seznamu zvuků** vyber některý z Brianů. **Brian May – sólo** je zvuk z Bohemian Rhapsody.','Přepni na **Pedály** a klepni na **Red Special**.','Dole nastav **Čím hraješ ty**. Nejlíp to funguje se snímačem u kobylky.','Vyber polohu podle skladby, nebo si snímače přepni sám.'],
 ['!','Brian May nepřepíná aparáty. Zkreslení čistí hlasitostí na kytaře a varianta **Sloka** to udělá za tebe. Se skutečnou kytarou stáhni její knoflík.'],
 'Aparát je skutečný Vox AC15, menší bratr AC30. Snímek opravdového AC30 naplno s treble boosterem si můžeš stáhnout ve **Výbavě** na kartě **Stáhnout**.',['>','Otevřít zvuky','list']]],
['mujpedal','Postav si vlastní pedál','Víc efektů v jedné krabičce',[
 'Do jednoho pedálu dáš až 8 efektů a ven vyvedeš jen knoflíky, které chceš mít po ruce. Celý se pak zapíná jedním šlápnutím.',
 ['1','V **Pedálech** klepni na **Přidat** a nahoře na **Postavit vlastní pedál**.','Vyber začátek, třeba **Nebeské echo**, nebo **Prázdný**.','Klepni na **Přidat efekt**. Zvuk jde shora dolů, pořadí změníš šipkami.','U knoflíku, který chceš mít na pedálu, klepni na hvězdičku.','Pojmenuj ho, vyber barvu a dej **Uložit pedál**.'],
 ['k',['Jeden knoflík na víc věcí','V části **Knoflíky na pedálu** klepni na tři tečky a dej **Spojit s knoflíkem**. Jedno otočení pak změní obojí.'],['Opačný směr','Tamtéž je **Otočit směr**. Jedna věc přibývá, druhá ubývá.'],['Pozdější úprava','Klepni na pedál v řetězci a pak na **Upravit pedál**. Změna platí ve všech zvucích, které ho používají.'],['Smazání','Tvoje zvuky zůstanou stejné, pedál se v nich rozloží na jednotlivé efekty.']],
 ['>','Přidat pedál','pal']]],
['nastroje','Kytara jako jiný nástroj','Varhany, smyčce, piano, sbor a další',[
 'Appka pozná tóny, které hraješ, a zahraje je jiným nástrojem. Umí jednotlivé tóny i akordy.',
 ['1','V **Seznamu zvuků** klepni na štítek **Hudební nástroje** a vyber si.','Hraj čistě a nech tóny doznít. Struny, které nehraješ, tlum.','Když se objeví tón navíc, stáhni tónovou clonu na kytaře a přepni na krční snímač.'],
 ['k',['Oktáva','Posune nástroj níž nebo výš. Violoncellu sluší −1, flétně +1.'],['Čistá kytara','Přimíchá původní kytaru. Trocha zakryje zpoždění.'],['Náběh a Doznění','Dlouhý náběh se hodí na smyčce, krátký na piano.'],['Dynamika','Doleva hraje pořád stejně silně, doprava poslouchá sílu úderu.']],
 ['!','Nástroj se ozve asi o 50 ms později, než hrábneš, protože appka nejdřív musí tón poznat. Na rychlé běhy se nehodí, na akordy a pomalé melodie ano.'],
 'Nástroj můžeš dát i do vlastního pedálu nebo ho přidat do kteréhokoli zvuku přes **Přidat**.']],
['slovnik','Slovníček pedálů','Co dělá každý pedál a jeho knoflíky',[['pedaly']]],
['varianty','Sloka, refrén, sólo','Čtyři verze jednoho zvuku',[
 'Během písničky nemusíš přepínat celý zvuk. Stačí varianta.',
 ['k',['Základ','Zvuk, jak je.'],['Sloka','Čistší, bez zkreslujících pedálů.'],['Refrén','O něco hlasitější a hutnější.'],['Sólo','Skutečné sólové nastavení podle kytaristy: jiné pedály, víc gainu a středů, často kvákadlo nebo ozvěna. Ukázka při něm hraje sólo.']],
 ['1','Klepni na variantu. Poprvé ji appka sama připraví.','Dolaď ji, jak chceš. Ostatní varianty zůstanou, jak byly.','Klepni na **Uložit**, uloží se všechny čtyři najednou.'],
 'Varianty mají společné pedály i pořadí. Liší se v tom, co je zapnuté a jak jsou nastavené knoflíky.']],
['ulozit','Ukládání a záloha','Ať o nic nepřijdeš',[
 ['-','**Uložit** vytvoří tvůj zvuk. Najdeš ho pod štítkem **Moje**.','Tovární zvuky se nikdy nepřepíšou.','U vlastního zvuku se appka zeptá, jestli ho přepsat, nebo uložit jako nový.','Tři tečky u vlastního zvuku ho přejmenují, nasdílejí nebo smažou.','Když appku zavřeš uprostřed úprav, příště tě v nich nechá pokračovat.'],
 ['!','Odinstalování appky smaže vlastní zvuky. Aktualizace přímo z appky je zachová. Zálohu si ulož třeba na Disk Google.'],
 ['>','Otevřít zálohu','set-bak']]],
['vybava','Aparáty, krabičky a reproboxy','Výměna a stahování dalších',[
 ['-','**Aparáty** jsou skutečné zesilovače nasnímané neuronovým modelem.','**Krabičky** jsou skutečné pedály nasnímané stejně.','**Reproboxy** jsou změřené bedny s mikrofonem. Zvuk mění víc, než bys čekal.'],
 'Klepnutím ho hned uslyšíš v právě hrajícím zvuku. Proužek u názvu ukazuje, jak moc aparát zkresluje. Začni záložkou **Doporučené**.',
 ['h','Stáhnout další'],
 ['k',['TONE3000','Tisíce aparátů zdarma. Jednou si tam založíš účet a do appky vložíš vlastní klíč, postup je přímo na té stránce.'],['Reproboxy z GitHubu','807 beden bez přihlášení. Vyber sadu a klepni na Stáhnout.'],['Ze souboru','Načte .nam, .json, .wav nebo celý .zip z telefonu.']],
 'Všechno stažené najdeš ve skupině **Moje stažené**.',
 ['>','Otevřít Výbavu','lib'],['>','Stáhnout další','get']]],
]],
['Nástroje',[
['skola','Kytarová škola','Lekce, tabulatury, videa a teorie',[
 ['-','Lekce jdou od nuly po styl tvých oblíbených kytaristů. Začít můžeš kdekoli, pořadí je jen doporučení.','**Poslechnout** zahraje cvičení nahranou skutečnou kytarou přes tvůj aparát.','**Hrát s bicími** odpočítá čtyři doby a ukazuje, kde právě jsi. S připojenou kytarou změří, kolik úderů jsi trefil a jak moc kolísáš.','**Po jednom tónu** čeká, dokud nezahraješ správný tón. Bez tempa a bez stresu.'],
 ['k',['Tempo','Začni tam, kde to zahraješ bez chyby. Appka sama nabídne o pět víc, když ti to jde.'],['Zvuk k lekci','Aparát, který se ke cvičení hodí. Tvůj zvuk se po zavření lekce vrátí.'],['Umím to','Označí lekci. Za den, tři dny, týden a dál ji appka nabídne k opakování.'],['Dnešní cvičení','Střídá novou látku a opakování po pár minutách.'],['Tóny na krku','Deset kroků, které tě naučí poznat každý tón. Každý ukáže jednu souvislost a vyzkouší tě z ní. Co zapomínáš, to se vrací v tréninku.'],['Videa','Otevřou se v YouTube. Vybíral jsem je podle názvu, autora a popisu.']],
 ['>','Otevřít školu','sko']]],
['tun','Ladička','Běžné ladění E A D G H e',[
 ['1','Zapni zvuk a přepni na kytaru.','Zahraj jednu strunu a nech ji znít.','Dolaď ji, dokud ručka není v zeleném pruhu a nepíše **Sedí**.'],
 '**Ztlumit při ladění** vypne zvuk ve sluchátkách. Ladička běží i v Pódiu nahoře.',['>','Otevřít ladičku','too-tun']]],
['loop','Looper','Hraj sám se sebou',[
 ['1','Klepni na velké tlačítko a zahraj doprovod.','Druhým klepnutím smyčku uzavřeš, hned začne hrát dokola.','Třetím klepnutím nahraješ další vrstvu.'],
 '**Vrstva zpět** odebere poslední vrstvu, **Smazat** všechno. Smyčka si pamatuje zvuk, se kterým jsi ji nahrál, takže na sólo můžeš přepnout jiný.',['>','Otevřít looper','too-loop']]],
['drum','Bicí a metronom','Deset rytmů',[
 'Vyber rytmus, nastav tempo a dej **Spustit**. Tempo jde i naťukat prstem. Bicí hrají dál, i když se vrátíš k aparátu.',['>','Otevřít bicí','too-drum']]],
['bck','Podkresy','Doprovod k sólům a kapela v appce',[
 'V **Nástrojích** na kartě **Podkresy** najdeš čtyři části.',
 ['-','**Sóla** jsou podkresy ke známým sólům: Metallica, Guns N’ Roses, Queen, Pink Floyd, AC/DC a další.','**Volné hraní** jsou méně známé podkresy na improvizaci, roztříděné podle nálady a tóniny.','**Kapela** hraje přímo v appce, bez internetu a v libovolné tónině.','**Moje** jsou videa, která si přidáš sám.'],
 ['h','Přehrávač'],
 'Sóla a volné hraní jsou videa z YouTube, potřebují internet. Hrají přímo v appce a ty přes ně slyšíš svoji kytaru.',
 ['1','Vyber písničku. Když má víc verzí, přepneš je pod videem.','Dej **Nastavit zvuk**, appka vybere zvuk podle kytaristy.','Těžké místo zavři do smyčky: **Smyčka od** a **Smyčka do**.','Zpomal na 50 nebo 75 % a tempo vrať, až to půjde čistě.'],
 'Některá videa YouTube uvnitř jiné appky nepustí. Studio pak zkusí další verzi, nebo nabídne **Otevřít v YouTube**. S připojenou kytarou tě přes to uslyšíš dál.',
 ['!','Tóny nesedí o půltón? Kapely jako Guns N’ Roses často ladí níž. Posuň **Tóninu** pod videem o jeden půltón dolů a hmatník se přepíše.'],
 ['h','Přidání vlastního videa'],
 'V aplikaci YouTube dej u videa **Sdílet** a vyber **Aparátové studio**. Video se uloží do části **Moje**. Tóninu si k němu nastavíš jednou a appka si ji pamatuje.',
 ['h','Transpozice'],
 'Video transponovat nejde. Kapelu v appce ano, až o šest půltónů, a soubor z telefonu také, ve **Skladbě**. Tlačítko **Hrát s kapelou v appce** převezme tóninu z videa.',
 ['h','Čím hrát sólo'],
 'Hmatník ukáže pentatoniku, bluesovou nebo celou stupnici přesně pro zvolenou tóninu. V kapele ve skupině **Mody** se naučíš i dórskou, frygickou, lydickou a mixolydickou.',['>','Otevřít podkresy','too-bck']]],
['trk','Hraní se skladbou','Zpomalení a smyčka úseku',[
 ['1','**Vybrat skladbu** otevře soubory v telefonu. Musí to být soubor, ze Spotify ani YouTube hrát nejde.','Najdi místo, které chceš cvičit, a dej **Smyčka od**. Na jeho konci dej **Smyčka do**.','Stáhni **Rychlost**. Výška tónů zůstane stejná.','**Transpozicí** posuneš skladbu do jiné tóniny, tempo zůstane.'],['>','Otevřít skladbu','too-trk']]],
['rec','Nahrávání','Do souboru WAV',[
 'Velké tlačítko spustí a zastaví nahrávání. Můžeš nahrát jen kytaru, nebo i bicí a skladbu. Nahrávky najdeš v telefonu ve složce Hudba / Aparatove studio.',
 '**Uložit i čistou kytaru** přidá druhý soubor bez efektů. Později ho jde pustit přes úplně jiný aparát.',['>','Otevřít nahrávání','too-rec']]],
['match','Kopie barvy','Přibliž se zvuku z nahrávky',[
 ['1','Vyber skladbu v telefonu.','V záložce **Skladba** si smyčkou označ místo, kde kytara hraje pokud možno sama.','Vyber zvuk, který je vzoru nejblíž zkreslením.','Klepni na **Změřit a dorovnat** a osm sekund hraj něco podobného.'],
 'Appka přidá za reprobox ekvalizér, který barvu dorovná. Zkreslení ani efekty nekopíruje, ty nastav sám.',['>','Otevřít kopii barvy','too-match']]],
]],
['Na koncert a ke zkoušce',[
['podium','Pódium','Velká tlačítka na hraní',[
 ['-','Čtyři varianty, předchozí a další zvuk na velkých tlačítkách.','Nahoře běží ladička.','**Vypnout efekty** pustí čistou kytaru, **Tempo** naťukáš prstem.'],
 'Které zvuky šipky procházejí, nastavíš v Nastavení → Nožní pedály. Na koncert si je označ hvězdičkou a vyber **Oblíbené**.',['>','Otevřít Pódium','pod']]],
['dalka','Ovládání z tabletu','Telefon nech na zemi, zvuky měň odjinud',[
 'Druhý telefon nebo tablet otevře v prohlížeči stejné ovládání. Nic se na něj neinstaluje, funguje Android i iPad. Zvuk pořád počítá telefon u kytary.',
 ['h','Připojení'],
 ['1','Obě zařízení připoj ke stejné Wi-Fi. Kde žádná není, zapni na telefonu u kytary **hotspot** a tablet připoj k němu. Internet není potřeba.','V Nastavení klepni na **Ovládat z tabletu nebo jiného telefonu**.','Tabletem načti QR kód fotoaparátem. Nebo napiš do prohlížeče adresu a pak šestimístný kód.','Na telefonu klepni na **Ztmavit displej**. Černá obrazovka šetří baterii, zvuk i nožní pedály běží dál. Dvojím dotekem ji rozsvítíš.'],
 ['h','Co jde na dálku'],
 ['-','Zvuky, varianty, knoflíky, pedály, výměna aparátu a ukládání.','Ladička, bicí, looper, pouštění podkresu, který je v telefonu vybraný, a hlasitost.','Na velkém displeji vidíš seznam zvuků i pedály vedle sebe.','Můžeš připojit víc zařízení najednou. Každá změna se hned ukáže všude.'],
 ['h','Dobré vědět'],
 ['-','Stránku si v prohlížeči ulož mezi záložky. Kód zůstává stejný, adresa se může změnit, když se telefon připojí jinam.','Tablet si po výpadku spojení telefon najde sám.','Ovládat může jen ten, kdo má kód. **Změnit kód** odpojí všechny ostatní.','Telefon u kytary musí mít appku otevřenou. Displej mu ztmav, nezamykej ho.'],
 ['>','Připojit zařízení','dal']]],
['nohy','Nožní pedály','Přepínač, kvákadlo a hlasitost nohou',[
 'Nejlíp poslouží **Bluetooth MIDI přepínač** se čtyřmi tlačítky a zdířkou pro **expresní pedál**. Zvuková karta zabere jediný USB konektor telefonu, proto je Bluetooth jednodušší než kabel.',
 ['h','Zapojení'],
 ['1','Expresní pedál zapoj do zdířky EXP nebo PEDAL na přepínači.','Přepínač zapni a v Nastavení → Nožní pedály klepni na **Najít Bluetooth MIDI pedál**. Příště se připojí sám.','Klepni na **Nastavit krok za krokem**. Postupně sešlápni tlačítka, pak přejeď expresním pedálem.','Vyber, co mají tlačítka dělat, a potvrď.'],
 ['h','Kvákadlo a hlasitost jedním pedálem'],
 ['-','Kvákadlo vypnuté: expresní pedál řídí hlasitost, na patě je ticho.','Kvákadlo zapneš tlačítkem. Pedál pak hýbe kvákadlem a hlasitost jde naplno.','Po vypnutí kvákadla se hlasitost chytí, až pedál došlápneš na špičku. Zvuk tak neskočí.','Když zvuk kvákadlo nemá, appka ho přidá sama.','Se dvěma expresními pedály dej jednomu **Jen hlasitost** a druhému **Jen kvákadlo**. To se zapne pohybem a na patě vypne.'],
 ['h','Dobré vědět'],
 ['-','Každé tlačítko umí dvě věci, krátký stisk a podržení. Pedál musí posílat i puštění (režim momentary).','**Varianty** přepínají víc efektů najednou. Kvákadlo při změně varianty zůstane zapnuté.','Co zapneš nohou, se nehlásí jako neuložená úprava.','Když se pedál odpojí, hlasitost se vrátí naplno.','Funguje i USB MIDI pedál přes rozbočovač a levný Bluetooth pedál na otáčení stránek. Ten spáruj v nastavení telefonu.'],
 ['>','Otevřít nožní pedály','set-ped']]],
]],
['Když něco nejde',[
['potize','Řešení potíží','Nehraje, praská, brumí, zpožďuje',[
 ['h','Pedál nereaguje'],
 ['-','V Nastavení → Nožní pedály je dole **Poslední signál**. Když se při sešlápnutí nemění, pedál není připojený.','Bluetooth pedál může být spojený s jinou aplikací. Zavři ji a dej **Najít** znovu.','Přepínač zabírá jen každé druhé sešlápnutí? Přiřaď ho znovu, appka pozná, že drží stav.','Expresní pedál jde obráceně? Klepni na jeho řádek v seznamu.','Expresní pedál se skoro nehýbe? Potřebuje stereo (TRS) konektor. Zkus přepínač polarity na pedálu.'],
 ['h','Není nic slyšet'],
 ['-','Svítí vlevo nahoře kontrolka? Když ne, klepni na **Zapnout**.','Hýbe se vstup, ale výstup ne? Zapni aparát a přidej Hlasitost.',...(typeof PC!=='undefined'&&PC?['Se zapojenou kartou jde zvuk do ní. Sluchátka patří do karty, ne do telefonu.']:['Se zapojenou kartou jde zvuk do ní. Když máš sluchátka zapojená v telefonu, hraje appka do nich. Jinam ho pošleš v Nastavení → Zvuková karta.','Pořád ticho? Klepni vpravo nahoře na zdroj zvuku a pak na **Neslyším zvuk nebo chrastí**. Appka vyzkouší výstupy jeden po druhém.'])],
 ['h','Zvuk je slabý'],
 ['-','Přidej hlasitost na boku telefonu, když appka hraje.','V Nastavení → Hlasitost přidej **Celkem**, jde až na +12 dB.','Slabá je jen kytara? Pusť průvodce a dej **Změřit**.'],
 ['h','Ukázka hraje, kytara ne'],
 ['-','Vpravo nahoře musí být **Kytara**.','Bliká na kartě při hraní SIG? Když ne, zkontroluj kabel, hlasitost na kytaře a GAIN.','SIG bliká, ale v appce je ticho: Nastavení → Zvuková karta a přepni **Vstup 1** nebo **Vstup 2**.','Povol appce mikrofon v nastavení telefonu.'],
 ['h','Telefon kartu nevidí'],
 ['-','Svítí na ní POWER? Redukce musí umět OTG, nabíjecí nestačí.','Kartu odpoj a znovu zapoj, když už je appka spuštěná.','Když se odpojuje nebo POWER nesvítí, nemá dost proudu. Pomůže USB rozbočovač s vlastním napájením.'],
 ['h','Slyším i čistou kytaru'],
 'Na kartě vypni **DIRECT MONITOR**.',
 ['h','Zvuk praská nebo se seká'],
 ['-','Nastavení → Praskání a zpoždění, volbu posuň doprava.','Vypni v telefonu úsporný režim baterie a zavři náročné appky.','Dva aparáty najednou jsou nejnáročnější. Zkus zvuk s jedním.','V Praskání a zpoždění je vidět zátěž a výpadky. Snímek téhle obrazovky je pro opravu nejužitečnější.'],
 ['h','Cítím zpoždění'],
 ['-','Nastavení → Praskání a zpoždění, volbu posuň doleva, dokud zvuk nezačne praskat.','Nepoužívej Bluetooth sluchátka, zpožďují o desetiny sekundy.','Skutečné zpoždění tam jde i změřit.'],
 ['h','Brumí to nebo šumí'],
 ['-','Zapni **Noise gate**.','Zkus odpojit nabíječku telefonu, bývá častým zdrojem brumu.','Odstup si s kytarou od monitoru, zdrojů a zářivek.','Uber Gain, zkreslení šum zesiluje.'],
 ['h','I čistý zvuk chrčí'],
 'Na kartě svítí CLIP. Uber **GAIN**, a když to nestačí, zapni **PAD**. Potom pusť průvodce a znovu změř sílu signálu.',
 ['h','Zapnu pedál a nic se nestane'],
 'Podívej se, jestli má dost **Podílu**, a poslouchej ve sluchátkách. Noise gate je slyšet jen v pauzách.',
 ['>','Praskání a zpoždění','set-lat'],['>','Zvuková karta','set-dev']]],
['verze','Aktualizace','Nová verze přímo z appky',[
 'Appka se po spuštění sama podívá, jestli je venku nová verze. Ručně to jde v Nastavení → Aktualizace, tam najdeš i číslo své verze. Zvuky a nastavení při tom zůstanou.','Při první aktualizaci se telefon zeptá na povolení instalovat z tohoto zdroje. Povol ho a vrať se do appky, instalace se otevře sama. Kdyby se to zaseklo, použij v okně aktualizace **Stáhnout v prohlížeči** a stažený soubor otevři. Appku kvůli tomu neodinstalovávej.',['>','Otevřít aktualizace','set-upd']]],
]],
];
if(typeof module!=='undefined')module.exports={NAVOD};
