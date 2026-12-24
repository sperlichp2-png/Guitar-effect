'use strict';
// Lidské vysvětlení bloků a knoflíků: typ: [co dělá, {knoflík: co dělá}]
const HELP={
 gate:['Ztiší šum a brum, když nehraješ.',{thr:'Od jaké síly pustí zvuk. Víc doprava = přísnější.',rel:'Jak pomalu se zvuk zavírá, aby neuřízl doznívání.'}],
 comp:['Srovná hlasitost úderů a prodlouží tón.',{sus:'Jak moc srovnává.',att:'Víc doprava = nechá projít cvaknutí trsátka.',mix:'Kolik komprimovaného zvuku přimíchat.',lev:'Hlasitost za kompresorem.'}],
 vol:['Hlasitost pod nohou, umí i pozvolný náběh jako housle.',{lev:'Poloha pedálu.',swell:'Tón naběhne potichu, bez úderu trsátka.',min:'Hlasitost v horní poloze pedálu.'}],
 wah:['Kvákadlo. Pohybuj pruhem, nebo ho nech reagovat na sílu hry.',{pos:'Poloha pedálu.',sens:'Jak silně reaguje na úder, u LFO rychlost.',q:'Jak výrazně kváká.',range:'Hlubší, nebo jasnější kvákání.'}],
 eq:['Přesné doladění barvy v deseti pásmech.',{lev:'Celková hlasitost.'}],
 aco:['Udělá z elektriky akustickou kytaru.',{body:'Dutina kytary.',top:'Lesk strun.',lev:'Hlasitost.'}],
 lof:['Rozbitý zvuk starých počítačů a rádií.',{bits:'Méně = víc rozbité.',rate:'Méně = tupější a drsnější.',mix:'Kolik efektu přimíchat.'}],
 drv:['Zkreslení před aparátem.',{gain:'Síla zkreslení.',tone:'Tmavší, nebo ostřejší.',lev:'Jak silně nakopne aparát.'}],
 cap:['Skutečná krabička nasnímaná neuronovým modelem.',{in:'Síla signálu do krabičky.',mix:'Kolik krabičky přimíchat.',lev:'Jak silně nakopne aparát.'}],
 amp:['Srdce zvuku. Skutečný zesilovač nasnímaný neuronovým modelem.',{gain:'Zkreslení. Doprostřed = přesně jak byl aparát nahraný.',bass:'Spodek.',mid:'Středy, díky nim je kytara v kapele slyšet.',treble:'Jas a ostrost.',pres:'Úplně nejvyšší tóny, vzduch.',vol:'Hlasitost tohoto zvuku.',tight:'Ubere spodek před zkreslením, rychlé riffy pak drží pohromadě.'}],
 dual:['Dva aparáty hrají najednou, jako ve studiu.',{gain:'Zkreslení prvního.',gain2:'Zkreslení druhého.',bass:'Spodek obou.',mid:'Středy obou.',treble:'Výšky obou.',pres:'Nejvyšší tóny.',vol:'Hlasitost zvuku.',tight:'Ubere spodek před zkreslením.',bal:'Poměr mezi nimi.',wide:'Jeden vlevo, druhý vpravo.'}],
 cab:['Reproduktor a mikrofon před ním. Bez něj zní aparát bzučivě.',{mix:'Poměr mezi dvěma mikrofony.',low:'Odřízne dunění pod touto hranicí.',high:'Odřízne syčení nad touto hranicí.',lev:'Hlasitost.',wide:'Mikrofony od sebe do stran.'}],
 cho:['Rozvlní a zdvojí zvuk, typické pro čisté kytary osmdesátek.',{rate:'Rychlost vlnění.',depth:'Hloubka.',mix:'Kolik efektu.'}],
 pha:['Kroutivý zvuk, Eddie Van Halen.',{rate:'Rychlost.',depth:'Hloubka.',fb:'Výraznost.',mix:'Kolik efektu.'}],
 fla:['Zvuk letícího tryskáče.',{rate:'Rychlost.',depth:'Hloubka.',fb:'Kovovost.',mix:'Kolik efektu.',man:'Výška, kolem které se pohybuje.'}],
 trm:['Pravidelně zeslabuje a zesiluje hlasitost.',{rate:'Rychlost.',depth:'Hloubka.'}],
 vib:['Pomalé kroužení, Jimi Hendrix.',{rate:'Rychlost.',depth:'Hloubka.',vib:'Doprava jen čisté vibrato.'}],
 rot:['Točící se reproduktor varhan.',{mix:'Kolik efektu.',drive:'Zkreslení reproduktoru.'}],
 rng:['Kovový robotický zvuk.',{freq:'Výška.',mix:'Kolik efektu.'}],
 oct:['Přidá nižší nebo vyšší oktávu.',{d1:'O oktávu níž.',d2:'O dvě oktávy níž.',up:'O oktávu výš.',dry:'Tvoje původní kytara.'}],
 pit:['Ohne tón pedálem nahoru nebo dolů.',{semi:'Kam se tón ohne, 12 = oktáva.',pos:'Poloha pedálu.',mix:'Kolik posunutého tónu.',cent:'Jemné rozladění.'}],
 har:['Druhá kytara, která hraje s tebou v tónině. Hraj po jednom tónu.',{mix:'Hlasitost druhé kytary.',wide:'Kytary do stran.'}],
 dly:['Ozvěna. Opakuje, co jsi právě zahrál.',{time:'Odstup opakování.',fb:'Kolikrát se zopakuje.',mix:'Hlasitost ozvěny.',tone:'Tmavší, nebo jasnější ozvěna.',mod:'Jemné rozvlnění jako na pásku.',duck:'Ozvěna počká, až dohraješ.'}],
 rev:['Dozvuk místnosti.',{dec:'Jak velký prostor.',tone:'Tmavší, nebo jasnější.',mix:'Kolik dozvuku.',pre:'Pauza před dozvukem, zvuk je pak zřetelnější.'}],
 dbl:['Z jedné kytary udělá dvě, vlevo a vpravo.',{time:'Rozdíl mezi nimi.',wide:'Šířka.'}],
};
const VHELP=['Nakopne aparát a rozzáří výšky.','Jen zesílí, barvu nemění.','Středový overdrive, blues i metal před aparátem.','Drsnější overdrive, Zakk Wylde.','Průhledný overdrive, čistý tón zůstává.','Měkké bluesové zkreslení.','Ostrá distortion devadesátek.','Hrubá a hutná distortion.','Fuzz s nekonečným sustainem.','Kulatý fuzz šedesátek, Hendrix.','Fuzz s oktávou navíc.','Motorová pila, severský death metal.'];
// Kam nový blok patří: nižší číslo je blíž ke kytaře
const RANK={gate:0,comp:1,wah:2,pit:3,oct:3,drv:4,cap:4,amp:5,dual:5,aco:5,cab:6,eq:7,lof:7,rng:7,har:8,pha:8,cho:8,fla:8,trm:8,vib:8,rot:8,vol:9,dbl:9,dly:10,rev:11};
const REC={
 amp:[['marshall-jcm800','Rock a hard rock. Slash, Zakk Wylde.'],['vox-ac15-top-boost','Cinkavý, při zesílení řve. Brian May.'],['fender-deluxe-reverb','Teplý čistý tón, blues a country.'],['fender-twin-normal','Křišťálově čistý.'],['roland-jc-120','Studeně čistý, miluje chorus.'],['dumble-overdrive-special','Hladký a zpěvný, blues a fusion.'],['magnatone-super-59-naplno','Vytočený lampák sedmdesátek.'],['marshall-jcm900-kanal-b-gain-12','Punk a devadesátky.'],['mesa-mark-iv','Stažený a rychlý. NOFX.'],['mesa-mini-rectifier','Široká stěna. Blink-182, nu metal.'],['jet-city-soldano-gain-6','Rocková sóla osmdesátek.'],['peavey-5150-block-letter','Metal s řízlými středy.'],['evh-5153-booster','Moderní metal, hodně zkreslení.']],
 pedal:[['ibanez-ts9','Klasika před zkreslený aparát.'],['boss-sd-1','Drsnější overdrive. Zakk Wylde.'],['klon-centaur-kopie','Průhledný, čistý tón zůstává.'],['boss-ds-1','Ostrá distortion. Nirvana.'],['proco-rat','Hrubá a hutná.'],['little-big-muff','Fuzz s dlouhým tónem. Pink Floyd.'],['boss-hm-2-svedsky','Motorová pila, death metal.'],['ep-booster','Jen zesílí a zahřeje.']],
 ir:[['celestion','Vyvážený rockový, dobrý začátek.'],['mesa','Hutný spodek, metal a punk.'],['v30-i5','Průrazné středy.'],['eminence','Kulatý, na čisté zvuky a blues.'],['univerzal-b','Jasný a otevřený.'],['uk-vintage','Měkčí, starý rock.']]};
const GH={'Fender a čisté':'Zvonivé čisté tóny, blues, country, funk.','Vox a Matchless':'Cinkavé, britské, indie a Queen.',Marshall:'Rock, hard rock, punk.','Vintage a Plexi':'Staré lampáky, šedesátá a sedmdesátá.','Mesa Boogie':'Od zpěvných sól po metal.','Peavey a EVH':'Metal a moderní rock.','Moderní high gain':'Nejtvrdší zkreslení.','Soldano, Splawn, Friedman':'Vylepšené Marshally, rocková sóla.',Boutique:'Ručně stavěné, hladké a drahé.',Rockman:'Uhlazený zvuk osmdesátek, Boston.','Celé aparáty s bednou':'Reprobox už je v nich, náš se vypne.','Krabičky':'Skutečné pedály.','Moje stažené':'Co sis stáhl nebo načetl.'};
// Žánry pro výběr a hledání (podle názvu zvuku)
const ZANR={rock:/^(Brian May|Slash|Jimi|David Gilmour – s|Eddie|Angus|Jimmy Page|Joe Sat|Steve Vai|Carlos|Eric|The Edge|Kurt|Tom |John Frus|Billy G|Matt|Jack W|Buckethead|Klasický|Hard rock|Rock’n|Britpop|Grunge|Garáž|Indie|Univerzální lead|Zakk)/,punk:/^(NOFX|Blink-182$|Billie|Johnny Ramone|The Offspring|Punk|Skate)/,metal:/^(Zakk|Tony|James|Kirk|Dave|Dimebag|John Pet|Yngwie|Rammstein|Korn|Moderní metal|Djent|Thrash|Švédský|Doom)/,blues:/^(Stevie|Eric Clap|B\. B\.|Billy G|Jimi Hendrix$|Mark Knop|Blues|Hladký boutique|Fusion|Jazz|Rock’n)/};
