# Dalle .voci di questa cartella ai TOML di data/enciclopedia: python3 genera.py. Le .voci sono la copia da correggere, i TOML si rifanno.
import re,sys,glob,os
FONTI={
'diag':"Il diario della guerra, i bollettini giorno per giorno: 14-18.ildiariodellaguerra.it",'stahl':"Amtliche Kriegs-Depeschen, bollettini austro-ungarici del 1918: stahlgewitter.com",'bovit':"Wikipedia, Bollettino della Vittoria e Bollettino di guerra n. 887: it.wikipedia.org",'avs':"Wikipedia, Aerial victory standards of World War I: en.wikipedia.org",'gazv':"La Gazzetta del Veneto, Udine, 30 luglio 1918: manoscrittisbhu.comune.udine.it",
'cam18':"Flight, 12 settembre 1918, pp. 1019-1020, The Sopwith Camel, con disegni quotati: brenthugh.com/flightgear",'camfm':"Their Flying Machines, Sopwith F.1 Camel (King; Mason; Bruce): flyingmachines.ru/Site2/Crafts/Craft25445.htm",'camw':"Wikipedia, Sopwith Camel: en.wikipedia.org/wiki/Sopwith_Camel",'clew':"Wikipedia, Clerget 9B: en.wikipedia.org/wiki/Clerget_9B",
'barw':"Wikipedia, William George Barker: en.wikipedia.org/wiki/William_George_Barker",'jerw':"Wikipedia, Alan Jerrard: en.wikipedia.org/wiki/Alan_Jerrard",'kisw':"Wikipedia, József Kiss: en.wikipedia.org/wiki/József_Kiss",'birw':"Wikipedia, Gerald Birks: en.wikipedia.org/wiki/Gerald_Birks",
'sp13':"Their Flying Machines, SPAD S.XIII (Davilla; Delve; Digmayer; didascalie): flyingmachines.ru/Site2/Crafts/Craft25468.htm",'sp13w':"Wikipedia, SPAD S.XIII: en.wikipedia.org/wiki/SPAD_S.XIII",'sp13ai':"Aircraft Investigation, SPAD S.XIII: aircraftinvestigation.info/airplanes/SPAD_S.XIII.html",'sp13mc':"This Day in Aviation, la prova di McCook Field del 27 aprile 1921: thisdayinaviation.com",'sp13si':"Smithsonian, l'abitacolo dello SPAD XIII «Smith IV»: airandspace.si.edu/multimedia-gallery/spad-xiii-cockpit",'sp13ta':"The Aerodrome, discussione sul volo dello SPAD XIII: theaerodrome.com/forum",
'spad':"Their Flying Machines, SPAD S.VII (Davilla; Flight; Sheps; Shavrov): flyingmachines.ru, Craft25466",'spadw':"Wikipedia, SPAD S.VII: en.wikipedia.org/wiki/SPAD_S.VII, e le edizioni italiana e francese",'tall':"F. Tallman, prova in volo di uno SPAD VII originale: combatace.com/forums/topic/43914",'spadp':"IPMS Stockholm, lo SPAD VII di Giorgio Pessi: ipmsstockholm.se",
'phx':"Their Flying Machines, Phönix D.I/D.II/D.III (Grosz, Haddow e Schiemer; Kondratiev; Keimel; Hauke): flyingmachines.ru/Site2/Crafts/Craft25510.htm",'phxw':"Wikipedia, Phönix D.I: en.wikipedia.org/wiki/Phönix_D.I",
'srtm':"NASA SRTM, altezze a un secondo d'arco, pubblico dominio: earthdata.nasa.gov",'dfw':"Their Flying Machines, DFW C.V (Thetford e Gray; Stroud; Herris; Cowin; Flight 1917): flyingmachines.ru/Site2/Crafts/Craft25583.htm",'dfwh':"J. Herris, DFW Aircraft of WWI: flyingmachines.ru/Site2/Arts/Art29077.htm",'alb5':"Their Flying Machines, Albatros D.V/D.Va (Thetford e Gray; Green; Davilla): flyingmachines.ru/Site2/Crafts/Craft25475.htm",'alb5w':"Wikipedia, Albatros D.V: en.wikipedia.org/wiki/Albatros_D.V",'merc':"Wikipedia, Mercedes D.III: en.wikipedia.org/wiki/Mercedes_D.III",'jasta':"Wikipedia, Jagdstaffel 1, 31 e 39: en.wikipedia.org/wiki/Jagdstaffel_39",'aero':"The Aerodrome, i reparti tedeschi in Italia (Kerr, da Over the Front): theaerodrome.com/forum/threads/german-aircraft-units-in-italy.10902",'difesa':"Ministero della Difesa, atti del congresso del 2017: difesa.it",
'sva':"Their Flying Machines, Ansaldo S.V.A.5 (Flight 1918; Jane's; Green; Davilla; Kondratiev): flyingmachines.ru/Site2/Crafts/Craft32953.htm",'svaw':"Wikipedia, Ansaldo SVA: en.wikipedia.org/wiki/Ansaldo_SVA e it.wikipedia.org",
're8':"Their Flying Machines, RAF R.E.8 (Hare; Bruce; Mason; King; Tapper): flyingmachines.ru/Site2/Crafts/Craft25546.htm",'gotha':"Their Flying Machines, Gotha G.IV (Grosz, Haddow e Schiemer; Herris; Putnam; Flight 1917): flyingmachines.ru/Site2/Crafts/Craft25529.htm",'aeg':"Their Flying Machines, AEG G.IV (Gray e Thetford; Herris; Flight 1918, rapporto sul G.105; Fotofax): flyingmachines.ru/Site2/Crafts/Craft187628.htm",'merw':"Wikipedia, Mercedes D.IVa (da Jane's 1918): en.wikipedia.org/wiki/Mercedes_D.IVa",'bristol':"Their Flying Machines, Bristol F.2B (Bruce; Barnes; Mason; Green; Thetford; Hauke; Flight 1919): flyingmachines.ru/Site2/Crafts/Craft25432.htm",'bripl':"A. Sephton, prova in volo del D8096, Pilot, 2016: pilotweb.aero",'falw':"Wikipedia, Rolls-Royce Falcon: en.wikipedia.org/wiki/Rolls-Royce_Falcon",'sia':"Their Flying Machines, SIA 7B (Davilla; Gentilli; Kondratiev; Swanborough; Jane's; rilievo austro-ungarico): flyingmachines.ru/Site2/Crafts/Craft25549.htm",'9jva':"The Vintage Aviator, Le Rhône 9J: thevintageaviator.co.nz/projects/engines",'ni27':"Their Flying Machines, Nieuport 17bis/24/27 (Davilla e Soltan; Davilla; Bruce; Gentilli; Stair; Digmayer): flyingmachines.ru/Site2/Crafts/Craft25463.htm",'ni27w':"Wikipedia, Nieuport 27: en.wikipedia.org/wiki/Nieuport_27",'ni24w':"Wikipedia, Nieuport 24: en.wikipedia.org/wiki/Nieuport_24",'sp3':"Their Flying Machines, SAVOIA-Pomilio SP.3 (Davilla; Davilla e Soltan; Gentilli; Digmayer): flyingmachines.ru/Site2/Crafts/Craft25720.htm",'sp3w':"Wikipedia, 22ª, 23ª, 26ª, 33ª e 36ª Squadriglia (da Gentilli e Varriale): it.wikipedia.org",'sp3l':"Linen Miraheze, SAVOIA-Pomilio S.P.3 (da Alegi e Lamberton): linen.miraheze.org/wiki/Savoia-Pomilio_S.P.3",'siaw':"Wikipedia, SIA 7: it.wikipedia.org/wiki/SIA_7 e en.wikipedia.org/wiki/SIA_7",'siawi':"World War I, SIA 7B1, da un manoscritto ufficiale italiano del 1923: worldwar1.com/dbc/sia7b1.htm",'siafc':"Il Fronte del Cielo, ricognizione e caduti per regione: ilfrontedelcielo.it",'pom':"Their Flying Machines, Pomilio PC/PD/PE (Davilla; Kondratiev; Digmayer): flyingmachines.ru/Site2/Crafts/Craft25548.htm",'phc':"Their Flying Machines, Phönix C.I (Grosz, Haddow e Schiemer; Keimel; Kondratiev; Hauke): flyingmachines.ru/Site2/Crafts/Craft25602.htm",'phcw':"Wikipedia, Phönix C.I: en.wikipedia.org/wiki/Phönix_C.I",'barac28':"Wikipedia, Francesco Baracca e Flik 28; The Aerodrome, Francesco Baracca: theaerodrome.com/aces/italy/baracca.php",
'ufag':"Their Flying Machines, UFAG C.I (Grosz, Haddow e Schiemer; Keimel; Kondratiev; Hauke): flyingmachines.ru/Site2/Crafts/Craft224314.htm",
'hd1':"Wikipedia, Hanriot HD.1: en.wikipedia.org/wiki/Hanriot_HD.1",'hd1rof':"Rise of Flight, Hanriot HD.1 (cita Windsock Datafile 12): riseofflight.com/store/aircraft/hanriot-hd1",'hd1am':"Aeronautica Militare, Hanriot HD.1: aeronautica.difesa.it/2023/10/09/hanriot_hd1",
'hd1vdv':"Hanriot HD.1 del museo di Vigna di Valle, fotografie: commons.wikimedia.org/wiki/Category:Hanriot_HD.1_at_Museo_Vigna_di_Valle",'hd1bar':"Vintage Aviation News, il progetto Hanriot «Baracchini»: vintageaviationnews.com",
'd3':"Wikipedia, Albatros D.III: en.wikipedia.org/wiki/Albatros_D.III",'herris':"J. Herris, Albatros Aircraft of WWI, vol. 4: flyingmachines.ru/Site2/Arts/Art29083.htm",'d3man':"Manuale del modello Albatros D.III (Oef.) 253.24: simshack.net",
'avi':"Their Flying Machines, Aviatik (Berg) D.I (Grosz, Haddow e Schiemer; Kondratiev; Keimel): flyingmachines.ru/Site2/Crafts/Craft25502.htm",'avw':"Wikipedia, Aviatik (Berg) D.I: en.wikipedia.org/wiki/Aviatik_(Berg)_D.I",
 'saml':"Wikipedia, SAML S.2: it.wikipedia.org/wiki/SAML_S.2",'saml2':"Their Flying Machines, SAML S.1/S.2 (Davilla, Gentilli, Sheps): flyingmachines.ru/Site2/Crafts/Craft25719.htm",'fronte':"Il Fronte del Cielo, solstizio, ultima estate, ricognizione: ilfrontedelcielo.it",
'brc':"Wikipedia, Hansa-Brandenburg C.I (da Grosz, Haddow e Schiemer): en.wikipedia.org/wiki/Hansa-Brandenburg_C.I",'owers':"Their Flying Machines, didascalie da C. Owers, Hansa-Brandenburg Aircraft of WWI: flyingmachines.ru/Site2/Arts/Art29075.htm",
'9j':"Wikipedia, Le Rhône 9J: en.wikipedia.org/wiki/Le_Rhone_9J",'rot':"Wikipedia, Rotary engine: en.wikipedia.org/wiki/Rotary_engine",'rothn':"HistoryNet, The Truth About Rotaries: historynet.com/the-truth-about-rotaries.htm",
'ad6':"Wikipedia, Austro-Daimler 6: en.wikipedia.org/wiki/Austro-Daimler_6",'a12':"Wikipedia, Fiat A.12: en.wikipedia.org/wiki/Fiat_A.12",'a12b':"Aircraft Investigation, Fiat A.12 bis: aircraftinvestigation.info/airplanes/FIAT_A-12bis.html",'bz4':"Wikipedia, Benz Bz.IV: en.wikipedia.org/wiki/Benz_Bz.IV",
'vick':"Wikipedia, Vickers machine gun: en.wikipedia.org/wiki/Vickers_machine_gun",'ding':"Dinger's Aviation Pages, armi di bordo: dingeraviation.net/machineguns/aircraftmguns.htm",'schw':"Wikipedia, Schwarzlose machine gun: en.wikipedia.org/wiki/Schwarzlose_machine_gun",
'rev':"Wikipedia, FIAT-Revelli Mod. 1914: it.wikipedia.org/wiki/FIAT-Revelli_Mod._1914",'inc':"British Military Ammunition, .303 incendiarie: sites.google.com/site/britmilammo",'ap':"British Military Ammunition, .303 perforanti: sites.google.com/site/britmilammo",'espl':"British Military Ammunition, .303 esplosive: sites.google.com/site/britmilammo",'ball':"British Military Ammunition, .303 ordinarie Mk VI-VIIIz: sites.google.com/site/britmilammo",
'fspb':"Field Service Pocket Book, tavola di penetrazione: heritage.christchurchcitylibraries.com",'m5':"Wikipedia, 8 cm FK M. 5: en.wikipedia.org/wiki/8_cm_FK_M._5",'m14':"Wikipedia, 8 cm L/30 M. 14 R.: en.wikipedia.org/wiki/8_cm_L/30_M._14_R.",'aa':"Warfare History, WWI Antiaircraft Weapons: warhistory.org",
'shr':"Wikipedia, Shrapnel shell: en.wikipedia.org/wiki/Shrapnel_shell",'ham':"D. T. Hamilton, Shrapnel Shell Manufacture: gutenberg.org/ebooks/78213",'fuze':"Notes on Austro-Hungarian Fuzes: bulletpicker.com",'rosso':"CombatACE, discussione 88443, testimonianza di seconda mano sul fumo rosso italiano: combatace.com",
'f18':"Wikipedia, Fiat 18: en.wikipedia.org/wiki/Fiat_18",'av':"Wikipedia, Cannone da 75/27 A.V.: en.wikipedia.org/wiki/Cannone_da_75/27_A.V.",'ck':"Wikipedia, 75/27 C.K.: it.wikipedia.org/wiki/75/27_C.K.",'cance':"H. Cance, disegno del C.K. su Itala X: hubertcance.com",'ckwt':"Forum War Thunder, 75/27 C.K. su Ceirano: forum.warthunder.com",
'carc':"Wikipedia, Carcano: en.wikipedia.org/wiki/Carcano",'m95':"Wikipedia, Mannlicher M1895: en.wikipedia.org/wiki/Mannlicher_M1895",'elmo':"Ministero della Difesa, I 100 anni dell'elmetto italiano: musei.difesa.it",'giubba':"Catalogo generale dei beni culturali, giubba da ufficiale d'artiglieria: sigecweb.beniculturali.it",'aufan':"austro-hungarian-army.co.uk, uniformi della fanteria",'m17':"valka.cz, elmetto M17: en.valka.cz/16310-Prilba-M17",
'kari':"Asta Karinis, tenuta di volo italiana: onebid.gr",'less':"Archivio Lessing, aviatori austro-ungarici: archive.lessingimages.com",
'pars':"Wikipedia, Parseval-Sigsfeld kite balloon: en.wikipedia.org/wiki/Parseval-Sigsfeld_kite_balloon",'kite':"Wikipedia, Kite balloon: en.wikipedia.org/wiki/Kite_balloon",'avorio':"Wikipedia, Avorio-Prassone kite balloon: en.wikipedia.org/wiki/Avorio-Prassone_kite_balloon",
'cap':"Wikipedia, Battle of Caporetto: en.wikipedia.org/wiki/Battle_of_Caporetto",'cam':"Wikipedia, Corpo Aeronautico Militare: en.wikipedia.org/wiki/Corpo_Aeronautico_Militare",'istr':"Wikipedia, Air Battle on Istrana: en.wikipedia.org/wiki/Air_Battle_on_Istrana",'sols':"Wikipedia, Battaglia del solstizio: it.wikipedia.org/wiki/Battaglia_del_solstizio",'piave2':"Wikipedia, Second Battle of the Piave River: en.wikipedia.org/wiki/Second_Battle_of_the_Piave_River",'vien':"Wikipedia, Volo su Vienna: it.wikipedia.org/wiki/Volo_su_Vienna",'vv':"Wikipedia, Battle of Vittorio Veneto: en.wikipedia.org/wiki/Battle_of_Vittorio_Veneto",
'gras':"Wikipedia, Franz Gräser: en.wikipedia.org/wiki/Franz_Gräser",'udv':"Wikipedia, Ferdinand Udvardy: en.wikipedia.org/wiki/Ferdinand_Udvardy",'grub':"Wikipedia, Kurt Gruber: en.wikipedia.org/wiki/Kurt_Gruber_(aviator)",'stro':"Wikipedia, Ernst Strohschneider: en.wikipedia.org/wiki/Ernst_Strohschneider",'tic':"Wikipedia, Romolo Ticconi: en.wikipedia.org/wiki/Romolo_Ticconi",
'bar':"Wikipedia, Francesco Baracca: it.wikipedia.org/wiki/Francesco_Baracca",'sca':"Wikipedia, Silvio Scaroni: it.wikipedia.org/wiki/Silvio_Scaroni",'bcc':"Wikipedia, Flavio Baracchini: it.wikipedia.org/wiki/Flavio_Baracchini",'rea':"Wikipedia, Antonio Reali: it.wikipedia.org/wiki/Antonio_Reali",'bru':"Wikipedia, Godwin Brumowski: en.wikipedia.org/wiki/Godwin_Brumowski",'lin':"Wikipedia, Frank Linke-Crawford: en.wikipedia.org/wiki/Frank_Linke-Crawford",'fia':"Wikipedia, Benno Fiala von Fernbrugg: en.wikipedia.org/wiki/Benno_Fiala_von_Fernbrugg",'ari':"Wikipedia, Julius Arigi: en.wikipedia.org/wiki/Julius_Arigi",
'kuk':"Wikipedia, Austro-Hungarian Aviation Troops: en.wikipedia.org/wiki/Austro-Hungarian_Aviation_Troops",'tand':"Wikipedia, Alessandro Tandura: it.wikipedia.org/wiki/Alessandro_Tandura",'bleed':"Università di Stoccarda, Bleed White, i piloti: hi.uni-stuttgart.de/wgt/ww-one",'secret':"Musei della Difesa, The Secret War on the Italian Front, p. 174 e 257: musei.difesa.it",'spot':"Warfare History, Spotting for the Army's Big Guns: warhistory.org",'gut':"Project Gutenberg n. 53508, sulle lastre 13 × 18: gutenberg.org",
'iso':"ISO 9613-1, assorbimento del suono nell'aria: iso.org/standard/17426.html",'naca':"Hubbard e Lassiter, NACA RM L51C27, 1951: digital.library.unt.edu",'filo':"Selfridge e altri, Creating Real-Time Aeroacoustic Sound Effects, 2018",'sparo':"Misure di picco delle armi da fuoco: pmc.ncbi.nlm.nih.gov/articles/PMC5634813",'pano':"Panorama, 1918, cielo del Grappa: panorama.it",
'pav':"Warfare History, The Air Battles over the Piave: warhistory.org",
'gazz':"Bollettini del Comando Supremo nella Gazzetta Ufficiale, 1917-1918 (docs/ricerca/08_meteo.md, M18)",'dalt':"H. Dalton, With British Guns in Italy (docs/ricerca/08_meteo.md, M7)",'trev':"Wikipedia, stazione meteorologica di Treviso Sant'Angelo: it.wikipedia.org",'zens':"Livelli del Piave a Zenson, Ufficio idrografico, in una tesi dell'Università di Padova (docs/ricerca/08_meteo.md, M24)",'ives':"H. E. Ives, Airplane Photography, 1920: gutenberg.org/ebooks/53508",'bish':"W. A. Bishop, Winged Warfare: gutenberg.org/ebooks/75637",'bott':"A. Bott, Cavalry of the Clouds: gutenberg.org/ebooks/31211",'walc':"S. Walcott, Above the French Lines: gutenberg.org/ebooks/62480",'sonn':"Sonnblick-Verein, annuario 1917-18: opac.geologie.ac.at",
'ives':"H. E. Ives, Airplane Photography, 1920: gutenberg.org/ebooks/53508",'ghs':"Their Flying Machines, aerei fotografici e radio austro-ungarici: flyingmachines.ru/Site2/Arts/Art62980.htm",'cava':"O. Cavara, Voli di guerra: gutenberg.org/ebooks/57977",
'benn':"W. Wedgwood Benn, In the Side Shows: archive.org/details/insideshows01stangoog",'carlo':"C. De Carlo, The Flying Spy: gutenberg.org/ebooks/46567",'pasto':"Un giornale neozelandese del 29 giugno 1918: paperspast.natlib.govt.nz/newspapers/MT19180629.2.9",'nova':"Wikipedia, V603 Aquilae: en.wikipedia.org/wiki/V603_Aquilae",'faro':"Bildarchiv Austria, proiettore austro-ungarico con apparecchio d'ascolto, 1° maggio 1918: europeana.eu",'fuochi':"Air & Space Magazine, The Last Bombing Run, diario del 1918: airspacemag.com",
'capr':"Their Flying Machines, Caproni Ca.1-Ca.3: flyingmachines.ru/Site2/Crafts/Craft25517.htm",
'flik102':"Vrtulník, Flik 102/G: vrtulnik.cz/ww2/flik_102.htm",'cielo':"Il fronte del cielo, reparti da bombardamento ed estate 1918: ilfrontedelcielo.it",'anci':"The Aerodrome, Giannino Ancillotto: theaerodrome.com/aces/italy/ancillotto.php",
'p06':"Wikipedia, Cannone da 75/27 modello 06: en.wikipedia.org/wiki/Cannone_da_75/27_modello_06",'p11':"Wikipedia, Cannone da 75/27 modello 11: en.wikipedia.org/wiki/Cannone_da_75/27_modello_11",'p149':"Wikipedia, Cannone da 149/35 A: en.wikipedia.org/wiki/Cannone_da_149/35_A",'p10':"Wikipedia, 10 cm M. 14 Feldhaubitze: en.wikipedia.org/wiki/10_cm_M._14_Feldhaubitze",'p15':"Wikipedia, 15 cm schwere Feldhaubitze M 14: en.wikipedia.org/wiki/15_cm_schwere_Feldhaubitze_M_14",'ahart':"Austro-Hungarian Army, ordinamento dell'artiglieria: austro-hungarian-army.co.uk/artyorg.html",'vetm':"Storia della medicina veterinaria, poster sugli animali a scopi militari: storiamedicinaveterinaria.com",'art17':"Ministero della Difesa, l'esercito italiano nella Grande Guerra: difesa.it/assets/allegati/66326/italiano.pdf",
'ffsl':"Free Firearm Sound Library, Still North Media, CC0: archive.org/details/FreeFirearmSoundLibrary",'doss':"Dossier del progetto, docs/ricerca",'mod':"Calcolo della simulazione",'commons':"Wikimedia Commons, le pagine dei singoli file: data/enciclopedia/foto/CREDITI.md",'deed':"Creative Commons, i testi delle licenze: creativecommons.org/licenses",
 'sol':"Wikipedia, Battaglia del solstizio: it.wikipedia.org/wiki/Battaglia_del_solstizio",'solde':"Wikipedia, Zweite Piaveschlacht: de.wikipedia.org/wiki/Zweite_Piaveschlacht",'vvit':"Wikipedia, Battaglia di Vittorio Veneto: it.wikipedia.org/wiki/Battaglia_di_Vittorio_Veneto",'sole':"Wikipedia, Second Battle of the Piave River: en.wikipedia.org/wiki/Second_Battle_of_the_Piave_River",
'solb':"L'artiglieria e la battaglia del Solstizio: battagliadelsolstizio.it",'afw':"Austria-Hungary's Last War, vol. 7 (Glaise-Horstenau, traduzione di Hanna): austria-forum.org",
'awm':"Australian War Memorial, Wartime 84, l'avvistamento delle vampe: awm.gov.au/wartime/84",'secw':"Ministero della Difesa, The Secret War on the Italian Front 1915-1918, pp. 104-105: musei.difesa.it",'hbr':"British Artillery, l'elenco delle batterie nemiche: britishartillery.co.uk/p_artyint-cb.htm",'fono':"U.S. Army, la misura del suono: army.mil/article/184559",
'hnet':"HistoryNet, World War I American Caproni pilots in Italy: historynet.com",'fiore':"Air & Space Forces Magazine, Fiorello: airandspaceforces.com/article/0610fiorello",'deroit':"D. De Roit, tesi, Università di Padova: thesis.unipd.it/handle/20.500.12608/41320",
'lanct':"Tank Encyclopedia, Lancia 1ZM (da Pignato): tanks-encyclopedia.com/ww1/italy/lancia-1zm",'lancw':"Wikipedia, Lancia 1ZM: it.wikipedia.org/wiki/Lancia_1ZM e en.wikipedia.org/wiki/Lancia_1ZM",'albom':"Albo d'onore del Servizio della Motorizzazione, 1966, le motivazioni delle medaglie: pechino-parigi.it/files/albodonore.pdf",'alcov':"F. T. Marinetti, L'alcòva d'acciaio, romanzo di un testimone: gutenberg.org/ebooks/29035",'fdpd':"Fronte del Piave, diario del dicembre 1917: frontedelpiave.info",'z60':"Dossier 60 del progetto, docs/ricerca, con le fonti di ogni dato",'frmod':"Sheldon's EMU, Frera models e pubblicità del 1914 e 1915: cybermotorcycle.com/marques/frera",'frmus':"Museo Frera, motomitragliatrice, in cybermotorcycle.com/gallery/frera",'frgg':"Dalle Fusine, Motociclette Frera: lagrandeguerra.net/ggmotociclettafrera.html",'frmc':"Moto-Collection, Frera 4 HP 1914: moto-collection.org",'bianc':"Online Bicycle Museum, Bianchi mod. 1912: onlinebicyclemuseum.co.uk",'dits':"Ditsong Museums, The Bersaglieri and their Bianchi folding bicycles: ditsong.org.za",'fanfp':"Fanfara di Palazzolo, storia dei bersaglieri: fanfarapalazzolo.it",'trecb':"Enciclopedia Italiana, voce Bersaglieri: treccani.it",'panmo':"Panorama, Motociclette nella Grande Guerra (da A. Carrer): panorama.it",'z55':"Dossier 55 del progetto, docs/ricerca, con le fonti di ogni dato",
'z1':'Wikipedia, Fiat 15: en.wikipedia.org/wiki/Fiat_15',
'z2':"G. M. Trevelyan, Scenes from Italy's War, 1919 (Croce Rossa britannica sul fronte italiano)",
'z3':'Dossier 32 del progetto, docs/ricerca',
'z4':'Wikipedia, Giannino Ancillotto: it.wikipedia.org/wiki/Giannino_Ancillotto',
'z5':'Wikipedia, Giovanni Ancillotto: en.wikipedia.org/wiki/Giovanni_Ancillotto',
'z6':'Dossier 33 del progetto, docs/ricerca',
'z7':'Il Fronte del Cielo, motivazioni delle medaglie (Liguria, Marche, Venezia, estero): ilfrontedelcielo.it',
'z8':'armedconflicts.com, Otto Jindra (scritta dagli utenti)',
'z9':'Dossier 30 del progetto, docs/ricerca',
'z10':'Il Fronte del Cielo, motivazioni delle medaglie (Venezia, Vicenza, Emilia): ilfrontedelcielo.it',
'z11':'Wikipedia, Le Prieur rocket (parte tecnica senza fonti proprie): en.wikipedia.org/wiki/Le_Prieur_rocket',
'z12':'Wikipedia, Le Rhône 9C: en.wikipedia.org/wiki/Le_Rhône_9C',
'z13':'Smithsonian, Le Rhone Model C 9-Cylinder Rotary Engine: si.edu',
'z14':'Wikipedia, Lewis gun: en.wikipedia.org/wiki/Lewis_gun',
'z15':'Their Flying Machines, Nieuport 11/16, didascalie delle fotografie italiane: flyingmachines.ru/Site2/Arts/Art64646.htm',
'z16':'Their Flying Machines, Nieuport 11/16 (Davilla e Soltan; Gentilli; Bruce; Shavrov): flyingmachines.ru/Site2/Crafts/Craft25458.htm',
'z17':'Wikipedia, Nieuport 11: en.wikipedia.org/wiki/Nieuport_11',
'z18':'Wikipedia, 77a Squadriglia: en.wikipedia.org/wiki/77a_Squadriglia',
'z19':"Convenzione di Ginevra del 6 luglio 1906, artt. 6, 7 e 18-21; Regolamento dell'Aia del 1907, art. 27",
'z20':'Dossier 32 del progetto, docs/ricerca, con le fonti di ogni dato',
'z21':'Dossier 31 del progetto, docs/ricerca',
'z22':'Notes on German Shells, 1918, riportate nel Great War Forum',
'z23':'H. Barber, Aerobatics, 1918: archive.org',
'z24':'W. A. Bishop, Winged Warfare, 1918: gutenberg.org/ebooks/75637',
'z25':'O. Cavara, Voli di guerra, 1918: gutenberg.org/ebooks/57977',
'z26':'Dossier del progetto, docs/ricerca/50_piloti.md',
'z27':'P. R. Piccio, Istruzione provvisoria, 6 giugno 1918: ilfrontedelcielo.it',
'z28':'Dossier del progetto, docs/ricerca/48 e 50',
'z29':"O. Boelcke, An Aviator's Field Book, 1917: gutenberg.org/ebooks/30011",
'z30':'M. von Richthofen, Der rote Kampfflieger, 1917: gutenberg.org/ebooks/24572',
'z31':'Avvenire, 29 dicembre 2023, su Francesco Baracca',
'z32':'Portaferiti neozelandesi: nzetc.victoria.ac.nz',
'z33':'Posto di medicazione reggimentale: kumc.edu',
'z34':'Difesa contro gli aerei bassi: greatwarforum.org, smallarmsreview.com',
'z35':'M. L. Fackler, Wounding patterns of military rifle bullets, 1989: archive.org',
'z36':'Storia ufficiale britannica, 212.659 ferite: greatwarforum.org',
'z37':'Classi di emorragia: litfl.com',
'z38':'BigSoundBank, Joseph Sardin, CC0: bigsoundbank.com',
}
def q(s): return '"'+s.replace('\\','\\\\').replace('"','\\"')+'"'
def scrivi(b,out):
    r=b.strip('\n').split('\n'); t=[x.strip() for x in r[0].split('|')]; id_,tit,occ,cap,ordi=t[:5]; sch=t[5] if len(t)>5 else ''
    dati=[];viste=[];fonti=[];vedi=[];sez=[]
    for l in r[1:]:
        if l.startswith('D:'):
            p=[x.strip() for x in l[2:].split('|')]; assert len(p) in(2,3),l; dati.append('  ['+', '.join(q(x) for x in p)+'],')
        elif l.startswith('V:'):
            p=[x.strip() for x in l[2:].split('|')]; assert len(p)>=4,l
            s='  { tipo = '+q(p[0])+(', che = '+q(p[1]) if p[1] else '')+(', come = '+q(p[2].replace('¦','|')) if p[2] else '')+', testo = '+q(p[3])
            if len(p)>4: s+=', segni = ['+', '.join('[%s, %s, %s]'%(a.split(';')[0].strip(),a.split(';')[1].strip(),q(a.split(';')[2].strip())) for a in p[4:])+']'
            viste.append(s+' },')
        elif l.startswith('F:'):
            for k in l[2:].split(): fonti.append('  '+q(FONTI[k])+',')
        elif l.startswith('R:'): vedi+=l[2:].split()
        elif l.startswith('# '): sez.append([l[2:].strip(),[]])
        else:
            if not sez: sez.append(['',[]])
            sez[-1][1].append(l)
    o='titolo = %s\n'%q(tit)
    if occ:o+='occhiello = %s\n'%q(occ)
    o+='capitolo = %s\nordine = %s\n'%(q(cap),ordi)
    if sch:o+='scheda = %s\n'%q(sch)
    if dati:o+='dati = [\n'+'\n'.join(dati)+'\n]\n'
    if viste:o+='viste = [\n'+'\n'.join(viste)+'\n]\n'
    if vedi:o+='vedi = ['+', '.join(q(x) for x in vedi)+']\n'
    if fonti:o+='fonti = [\n'+'\n'.join(fonti)+'\n]\n'
    for a,c in sez: o+='\n[[sezioni]]\ntitolo = %s\ntesto = """\n%s\n"""\n'%(q(a),'\n\n'.join(x for x in c if x.strip()))
    open(os.path.join(out,id_+'.toml'),'w').write(o); return id_,vedi
qui=os.path.dirname(os.path.abspath(__file__)); out=os.path.join(qui,'..','..','..','data','enciclopedia')
ids=[];rif=[]
for f in sorted(glob.glob(os.path.join(qui,'*.voci'))):
    for b in re.split(r'^@@ ?',open(f).read(),flags=re.M)[1:]:
        i,v=scrivi(b,out); ids.append(i); rif+=[(i,x) for x in v]
print(len(ids),'voci'); print('rimandi rotti:',[x for x in rif if x[1] not in ids]); d=[i for i in set(ids) if ids.count(i)>1]; print('doppie',d)
