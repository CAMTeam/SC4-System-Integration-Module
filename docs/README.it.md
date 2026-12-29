# SC4SIM.dll – SC4 System Integration Module (CAM)

DLL del **SC4 System Integration Module (SIM)** del Colossus Addon Mod. Versione **1.15.0**.

## Ricompense dei consiglieri (Lua del SIM)

Maxis ha le funzioni per creare una reward solo per tre consiglieri: `create_reward_cityplanning`,
`create_reward_finances` e `create_reward_safety`. Il SIM aggiunge le altre quattro, così qualunque mod può far
consegnare le proprie reward dal consigliere giusto, **senza installare NEON**:

| Funzione | Consigliere |
|---|---|
| `create_reward_utilities('<IID edificio>')` | Utilità |
| `create_reward_transportation('<IID edificio>')` | Trasporti |
| `create_reward_environment('<IID edificio>')` | Ambiente |
| `create_reward_health_education('<IID edificio>')` | Salute e Istruzione |

Funzionano esattamente come `create_reward_cityplanning`: record `cSC4RewardAdvice` (classe 0xAA371C32),
`once = 0`, con il tipo di consiglio di quel consigliere. Ogni funzione è definita solo se nessun altro file la
definisce già.

Le funzioni sono **Lua**, nel file `lua/sim_advisor_rewards.lua`, che il SIM installa dentro
`1 CAM Core/CAM_LUA_Controller.dat` come script CA63E2A3 / 4A5E8EF6 / **8151A000**, pacchetto Lua
**0x0151A000**. Il gioco compila gli script nell'ordine del numero di pacchetto: gli script che usano queste
funzioni devono avere un numero più alto (NEON: 0x0BB35100). Non serve la DLL per usarle: una reward chiama la
funzione mentre il gioco compila lo script, prima che una DLL possa raggiungere il Lua della città.

Esempio:

```lua
--#-package:0c000000# -- un numero più alto di 0151a000
a = create_reward_utilities('E0C896CC')
function a.condition() ... end
a.title   = [[text@...]]
a.message = [[text@...]]
```

## Cosa fa la DLL: Lua

* Tabella Lua `sim` con `sim.version()`: gli script possono sapere se la DLL è installata
  (`if sim ~= nil and sim.version ~= nil then ... end`).
* All'apertura di una città controlla che il Lua del SIM sia caricato e che ogni funzione esista, e lo scrive in
  `SC4SIM.log`, accanto alla DLL:

```
[INFO] SC4 SIM DLL 1.15.0
[INFO] SIM Lua advisor rewards 1.0 loaded.
[INFO] create_reward_utilities: available
...
```

## Tralicci elettrici personalizzati (1.1.0)

Porting nel SC4SIM.dll della modifica **custom-powerlines** di caspervg
([sc4-render-services, ramo re/custom-powerlines](https://github.com/caspervg/sc4-render-services/tree/re/custom-powerlines),
`src/sample/power-pole-customization`). Solo la modifica dei tralicci: **non** contiene SC4RenderServices né
ImGui, e non serve installarli.

* **Cavi personalizzati**: un exemplar di prop traliccio può dichiarare, per ogni direzione, quanti cavi porta
  (1–15, `MaxPointsPerDirection`) e dove si attaccano, più larghezza, flessione, texture dei cavi e delle boe e
  texture delle fondazioni (proprietà 0xB22A0000–0xB22A0013, in `docs/power-pole-customization.md`). I prop senza
  queste proprietà restano identici a Maxis.
* **Stili di tralicci** (exemplar di stile in un .dat dalla 1.12, come `CAM_PowerPoleStyles.dat`, oppure
  `[PowerPoles.<nome>]` in `SC4SIM.ini`, che vince a parità di nome): modelli per ogni combinazione di direzioni
  (`REG.*`) e distanza tra i tralicci (`InterPoleDistance`, 1–50, Maxis 10). Con lo strumento linee elettriche,
  **Tab** passa allo stile successivo e **Maiusc+Tab** al precedente (solo per i nuovi tralicci); lo stile attivo
  è scritto in `SC4SIM.log`.
* **Linee FAR** (angoli 33,7° / 26,6° / 18,4° / 9,5°): il trascinamento si aggancia da solo agli angoli FAR e usa
  i modelli `FAR-*` dello stile o di `[PowerPoles.FAR]` (`docs/far-power-lines-design.md`). Tenere premuto Maiusc
  per una linea normale.
* **Trucco `keepwires`**: attiva/disattiva il mantenimento delle linee elettriche quando cambia la zona sotto.

Differenze dall'originale: nessun overlay ImGui (lo stato va nel log), impostazioni in `SC4SIM.ini` (sezione
`[SC4PowerPoleCustomization]`, più `DebugLog`), log in `SC4SIM.log`, e il director è un modulo guidato dal director
del SIM. Indirizzi, hook e proprietà sono quelli originali, quindi funziona **solo con SimCity 4 1.1.641**: con
un'altra versione la DLL lo scrive nel log e non installa le patch. Se è caricata anche
`SC4PowerPoleCustomizationSample.dll`, il SIM lascia i tralicci a quella (modificano lo stesso codice del gioco):
installarne una sola.

Codice in `src/powerpoles` (LGPL 2.1, `src/powerpoles/LICENSE-sc4-render-services.txt`), documentazione tecnica in
`docs/`, parser INI `vendor/mINI` (MIT).

## Linee elettriche attraverso zone e campi agricoli (1.3.0)

Aggiunta del SIM, non presente nel codice di caspervg. Nel gioco base `CellIsOKForPlacement` (0x0064FD00) vieta
i tralicci su qualunque casella con una zona, quindi una zona o un campo più largo della distanza tra i tralicci
interrompe la linea. Il SIM intercetta le chiamate 0x0064FF3E (controllo del trascinamento) e 0x006509AD
(`DeterminePolePositions`) e permette i tralicci sulle zone vuote e sui campi agricoli (lotti senza edificio); i
lotti con un edificio bloccano ancora. `CrossZones=false` in `SC4SIM.ini` la disattiva. Analisi completa in
`docs/power-lines-across-zones.md`. Da provare in gioco: con `DebugLog=true` il log scrive ogni casella cambiata.

## Zona rimossa sotto i nuovi tralicci (1.4.0)

`PlacePoles` (0x00651560) gira a ogni movimento del mouse durante il trascinamento, quindi il SIM registra solo le
caselle dei tralicci (chiamate 0x006522C8 e 0x006529CB) e le dezona quando il trascinamento finisce (hook di
`OnMouseUpL`, 0x00661F50, sul controllo di input degli strumenti di rete; `OnMouseDownL` dimentica le caselle di un
trascinamento annullato). Usa la stessa chiamata con cui il gioco dezona (`PlaceZone` con zona None). Non serve il
bypass di keepwires: il gestore dei cambi di zona (`UpdateOnZoneChange`, 0x006522F0) esce subito quando la nuova zona
è 0, quindi dezonare non ridisegna mai la linea (dalla 1.9.3 gli hook non dipendono più da keepwires). I lotti con un edificio non vengono toccati; su un campo
agricolo il gioco demolisce quel campo (non può togliere una sola casella a un lotto) e la fattoria ne fa crescere
di nuovi intorno al traliccio. Impostazioni: `DezoneUnderPoles` e `DezoneFieldCells` (entrambe `true`).

## Occupazione mista R, C e I (1.5.0, aggiornata in 1.5.1, 1.6.0, 1.7.0 e 1.7.1)

**Sperimentale: compilata e verificata staticamente, non ancora provata in gioco. Provarla su una copia della
città.**

Nel gioco base Allow Joint Occupancy fa solo dividere **una** capacità tra più tipi di occupanti. Il SIM permette a
un edificio di avere residenti, posti di lavoro commerciali e industriali con capacità indipendenti: due classi
(RC, RI, CI) o tutte e tre (RCI). L'industria è supportata dalla 1.6.0.

Un edificio è misto se il suo exemplar ha:
- `Allow Joint Occupancy` (0x27812836) = true;
- `Purpose` = Residence, Services, Office, Agriculture, Processing, Manufacturing o High Tech (la classe
  principale, cioè la zona in cui cresce);
- un `Capacity Satisfied` con tipi di almeno due classi e nessun altro tipo:
  - R: R$, R$$, R$$$;
  - C: CS$, CS$$, CS$$$, CO$$, CO$$$;
  - I: I-A 0x4100, I-D 0x4200, I-M 0x4300, I-HT 0x4400.

Gli altri edifici non cambiano. Esempi:
- RC: Purpose Residence, Wealth 2, `0x1020, 120, 0x3120, 30`;
- IC: Purpose Manufacturing, Wealth 2, `0x4300, 80, 0x3120, 10` (cresce nelle zone industriali);
- RCI: Purpose Residence, Wealth 2, `0x1020, 120, 0x3120, 20, 0x4300, 15`.

I tipi secondari devono avere la ricchezza dell'edificio. L'industria ha una ricchezza fissa nel gioco: I-A 1,
I-D 2, I-M 2, I-HT 3.

Per i lotti misti:
- `GetAvailableCapacity` (slot 52 della vtable del lotto) rende indipendenti le classi; dentro una classe
  i tipi (es. R$ e R$$, o I-D e I-M) restano esclusivi, come in un edificio senza occupazione congiunta;
- `GetOccupancy` (slot 61) conta solo la classe principale;
- la popolazione secondaria la riempie il gioco stesso: `cSC4GrowthDeveloper::DoIdle` (0x006B5F20) chiama
  `UpdatePopulation` (0x00706BC0) per ogni tipo di sviluppatore su ogni tratto, e lo sviluppatore CS$$ riempie anche i
  lotti R$$ misti tramite lo slot 52. Per questo i tipi secondari devono avere la ricchezza dell'edificio (R$$ con
  CS$$). La 1.5.0 li impostava una volta al mese; la 1.5.1 toglie questo passaggio;
- il censimento della domanda (`PerformCensus`, chiamate 0x006A7475 e 0x006A74AB) conta anche i tipi secondari.

Il trucco `MixedOccupancy` (solo con `[SC4SIM] DebugCheats=true`) scrive ogni lotto misto in `SC4SIM.log` e segnala i tipi secondari con una ricchezza
diversa da quella del lotto (il gioco non li riempie); non cambia niente. Con `DebugLog=true` lo stesso resoconto
viene scritto a ogni inizio mese. Limiti:
- viaggi (1.7.0): il gioco crea i viaggi solo in base alla zona del lotto (pendolari in zona R, merci in zona I,
  niente in zona C) e lascia a ogni lotto un solo tipo di viaggio. L'hook di `UpdateTrafficVolume` (0x006C27E0)
  fa fare il pendolarismo anche ai residenti secondari e la consegna merci anche all'industria secondaria, con le
  formule del gioco; un lotto può avere sia pendolari sia merci. Dalla 1.7.1 l'hook di `GetJobs` (slot 64)
  aggiunge i posti di lavoro secondari C e I alla capacità di viaggio del lotto (proprietà 0x8A0B4100, scritta da
  `UpdateJobs` 0x006BF6A0), che è ciò che il pathfinder controlla per scegliere la destinazione: i pendolari
  possono quindi lavorare nei negozi e nell'industria secondaria. `MixedTraffic=false` disattiva entrambe le cose.
  Dalla 1.13.3 l'hook restituisce di nuovo il valore del gioco (perso dalla 1.11.1): le variabili `#jobs_low_wealth#`,
  `#jobs_medium_wealth#` e `#jobs_high_wealth#` di sc4-query-ui-hooks non mostrano più 0;
- la finestra di query mostra solo la capacità principale;
- senza la DLL torna la regola originale.

Analisi completa in `docs/mixed-occupancy.md`. Impostazioni: `[MixedOccupancy] Enabled`, `DebugLog` e `MixedTraffic`.

## Zona industriale manifatturiera I-M (1.8.0)

**Attiva di default (`Enabled=true` in `[ManufacturingZone]`; `false` la disattiva; vale per ogni città aperta).** Verificata sull'eseguibile
1.1.641 (disassemblato ed emulato) e provata in gioco. Provarla prima su una copia della regione.**

Nel gioco base gli sviluppatori I-D, I-M e I-HT chiedono tutti la zona 8, e la zona 9 accetta gli edifici della zona 8:
niente separa l'industria manifatturiera. Il gioco ha 16 tipi di zona fissi e il salvataggio è dimensionato su 16,
quindi la nuova zona **riusa uno slot**: Spaceport (13) di default, oppure Military (10) con `ZoneSlot`.

Cosa cambia (indirizzi della 1.1.641, dalle note di decompilazione):
- `GetConstructionInfo` (0x006B38E0, vtable dello sviluppatore): lo sviluppatore I-M chiede lo slot. I-M cresce solo
  lì; I-D e I-HT chiedono ancora la zona 8 e non ci entrano mai;
- `GrowthStageFitsInZone` (0x00695340): ogni stadio va bene nello slot (altrimenti ogni lotto fallisce con il
  motivo 6, WrongZone). Senza questo hook il modulo non cambia niente;
- niente controllo di ricchezza sul valore del terreno nello slot, come nelle zone 7, 8 e 9 (`IgnoreLandValue`):
  `IsSuitableForConstruction` (0x00695430) fa quel controllo solo se il profilo non ha un intervallo di valore del
  terreno, quindi il reindirizzamento dà al profilo I-M l'intervallo 0-255. Non si sovrascrive il risultato, perché
  dopo il valore del terreno c'è ancora un controllo sullo stato del lotto;
- `IsRCIZone` (0x004DC300): vero anche per lo slot (`RCIZoneHook`);
- `PlaceZone` (vtable del gestore zone): con il pennello `IMZone` attivo lo strumento Industria densa piazza la zona I-M;
- all'avvio, senza override dell'exemplar Zone Manager (così i mod di zonizzazione restano compatibili): dimensioni,
  costi e pendenza massima dell'industria media, texture e colore arancio bruciato, cursore proprio, niente frecce
  dei lotti, tooltip industriale con il nome "Manufacturing Industrial" e la domanda della sola I-M; i lotti I-M delle
  zone 8 e 9 crescono anche nello slot. La voce "Manufacturing Industrial" è nel menu delle zone industriali
  (`SC4SIM_ManufacturingZone.dat`).

Sicurezza: le note non danno i byte né le firme, quindi la DLL misura tutto prima di applicare le patch. Le funzioni
virtuali si cercano nella vtable per indirizzo. `GrowthStageFitsInZone` e `IsRCIZone` sono funzioni pure: la DLL le
chiama per ogni ingresso possibile, confronta le risposte con le regole delle note, misura la convenzione di chiamata
e l'ordine degli argomenti, e la sostituta risponde dalla tabella registrata aggiungendo solo lo slot. Il campo della
zona nel profilo di costruzione si trova chiamando l'originale per sviluppatori con zona nota. Se qualcosa non torna,
non viene installato niente e il log spiega perché.

Verifica sull'eseguibile: `GrowthStageFitsInZone` è `__cdecl (stadio, zona)`, `GetConstructionInfo` scrive la zona
a +0x00 ed è lo slot 9 della vtable dello sviluppatore, `IsRCIZone` e `PlaceZone` sono gli slot 13 e 11 della vtable
del gestore zone, senza chiamate dirette. Dettagli in `docs/manufacturing-zone.md`.

Trucchi: `IMZone` attiva/disattiva il pennello, `IMZoneConvert` converte in zona I-M ogni casella vuota di industria
densa, `IMZoneInfo` (solo con `[SC4SIM] DebugCheats=true`) scrive stato e contatori in `SC4SIM.log`.

Limiti: una città salvata con zone I-M e aperta senza il modulo le vede come Spaceport;
inquinamento, traffico e crimine potrebbero trattare la zona come lo slot originale. Analisi completa e punti da
verificare in gioco in `docs/manufacturing-zone.md`. Impostazioni: `[ManufacturingZone]`.

## Afterlife (1.9.0-1.9.4)

Versione DLL dell'Afterlife del pacchetto (Winners in Paradiso, Sinners all'Inferno, popolazioni native, clienti e
vittime I.M.P., redenzioni), con le notizie nel ticker e righe nelle query di chiesa e cimitero. Le statistiche sono
**fittizie e cosmetiche**: la simulazione vera non cambia. Dalla 1.9.3:
- i morti di base vengono dall'aspettativa di vita del gioco (`game.ga_life_exp`), più le "ondate" dei quartieri in
  cui il simulatore residenziale azzera l'età media (vecchiaia, o morti premature dove l'aspettativa di vita è sotto
  l'età di reset);
- il giudizio usa l'istruzione (EQ, scala 0-200, riferimento 100) della fascia di ricchezza dei morti;
- Hellborn e Heavenborn superano sempre le anime all'Inferno e in Paradiso;
- i totali vengono salvati nel file della città (un record di SC4SIM) quando si salva; `SC4SIM_Afterlife.ini` si legge
  solo per le città salvate prima della 1.11.1;
- servizi funerari (1.9.4): cimiteri e crematori raccolgono i morti dei quartieri nel loro raggio (capacità in tombe o
  in salme al mese, dalle proprietà `0x5C4DD001`-`0x5C4DD003` di New_Properties.xml-patches); i morti non raccolti
  abbassano la salute del loro quartiere e una notifica avvisa. Dettagli in `docs/deathcare.md`.

Dettagli in `docs/afterlife.md`. Impostazioni: `[Afterlife]` di `SC4SIM.ini`.

## Correzioni del gioco (1.9.3, 1.10.0)

`cSC4Lot::UpdateJobs` confronta i posti di lavoro $$ e $$$ con la capacità di viaggio $: se differiscono da quella di
meno del 10% non vengono mai scritti, e i pendolari di quella ricchezza non trovano lavoro lì (il bug "l'industria
high-tech non ha posti $$$", che colpisce anche la clinica, le centrali solari e nucleari e i lotti misti). Due byte
fanno leggere a ogni controllo la propria ricchezza; non servono correzioni ai dati. Impostazione:
`[GameFixes] TripCapacityWealthFix` (attiva di default). Dettagli in `docs/game-fixes.md`.

**Slider di finanziamento fantasma (1.10.0).** Quando una mod cambia il costo mensile di edifici civici già presenti in
città (scuole, ospedali, polizia, pompieri, centrali), la somma dei costi salvata dal gioco per ogni tipo di edificio
non coincide più con i costi reali. Il ricalcolo mensile allora sposta gli slider verso lo 0 % o il 120 %. Con la
correzione, all'apertura della città e prima di ogni ricalcolo mensile, i dipartimenti riallineano quella somma ai
costi attuali degli edifici, contati come li conta il gioco. Gli slider restano dove li hai messi, il nuovo costo vale
subito anche per gli edifici esistenti e non serve demolire nulla. Solo SimCity 4 1.1.641.

- `[GameFixes] FundingSliderFix` (attiva di default).
- `FundingSliderResetStuck` (disattivata di default): all'apertura della città riporta al 100 % i dipartimenti
  corretti che erano a 0 % o al massimo.
- Cheat `FundingResync`: riallinea subito (solo con `[SC4SIM] DebugCheats=true`, è diagnostico).
- Cheat `FundingReset [percentuale]`: imposta tutti gli slider, 100 di default. Serve a ripristinare gli slider già
  spostati dal bug.

**Voci di budget fantasma (1.10.0).** Il cheat `RemovePhantomBudgetItems <categoria> [all]` (Fire, Police, Jail,
Power, Education, Health) toglie dal budget gli edifici il cui plugin non è più installato, oppure tutta la categoria
con `all`. È il port di [sc4-remove-phantom-budget-items](https://github.com/0xC0000054/sc4-remove-phantom-budget-items)
di Nicholas Hayes (MIT), integrato con il consenso dell'autore. Se `SC4RemovePhantomBudgetItems.dll` è accanto a
`SC4SIM.dll`, SC4SIM lascia il cheat alla DLL separata: rimuovila per usare la versione integrata. Impostazione:
`[GameFixes] RemovePhantomBudgetItems`. Dettagli in `docs/game-fixes.md`.

**Upgrade dei porti (1.11.0).** I porti a stadi (BSC Functional Seaports) danno sollievo ai cap industriali (Demand
Satisfied) che cresce a ogni stadio. Quando un porto passa allo stadio successivo, il gioco toglie il contributo dello
stadio vecchio usando i valori del nuovo: ogni upgrade fa perdere sollievo per sempre, e il porto può finire per
consumare sollievo invece di darlo, fino a bloccare la crescita industriale. Con la correzione, prima dell'upgrade il
contributo dello stadio vecchio viene tolto con i suoi valori; dalla 1.13.2 quello del nuovo viene aggiunto subito, senza
mesi scoperti in attesa dell'aggiornamento mensile. I porti Maxis non sono colpiti. Le città già
salvate conservano il sollievo perso finora. È compatibile con SeaportDemandCapFix di Nicholas Hayes (interviene su
un'altra parte del codice). Solo SimCity 4 1.1.641. Impostazione: `[GameFixes] PortUpgradeFix` (attiva di default).
Dettagli in `docs/game-fixes.md`.

**Cap dei porti marittimi (1.11.0).** Il gioco moltiplica i viaggi dei porti per il fattore commerciale nel sollievo
industriale e per quello industriale nel sollievo commerciale: con i valori di default ogni viaggio dà 2 di sollievo
industriale invece di 20. La correzione fa usare a ciascun termine il proprio fattore. È il port di
sc4-seaport-demand-cap-fix di Nicholas Hayes (LGPL 2.1), integrato con il consenso dell'autore. Il cheat
`LogIndustrialDemandValues` (solo con `[SC4SIM] DebugCheats=true`) scrive in `SC4SIM.log` domande e cap industriali. Se `SC4SeaportDemandCapFix.dll` è
accanto a `SC4SIM.dll`, SC4SIM lascia la correzione alla DLL separata. Impostazione: `[GameFixes] SeaportDemandCapFix`
(attiva di default). Dalla 1.13.1, se un plugin corregge già il bug scambiando i due fattori nell'exemplar del
simulatore di domanda ("Demand Simulator Update for Seaports.dat" dei Functional Seaports), SC4SIM non tocca il codice
del gioco: le due correzioni insieme si annullavano e il sollievo industriale tornava a 2 per viaggio.

## Priorità degli avvisi di sottofinanziamento (1.10.0)

Il CAM include **Fixed Underfunded Notices (FUN)** di CoriBoom (CorinaMarie e Cyclone Boom), che rifà otto avvisi dei consiglieri:
- il sottofinanziamento di ospedali, scuole, biblioteche e musei;
- gli scioperi di ospedali, scuole, pompieri e polizia.

CoriBoom l'aveva pubblicato in due file che cambiano solo quattro priorità: "Urgent" e "Med-High". Con SC4SIM la
priorità si sceglie in `SC4SIM.ini`, sezione `[UnderfundedNotices]`:
- `Preset=Urgent` (tutti urgenti, come il file incluso nel CAM) oppure `Preset=MedHigh` (come l'altro file);
- una chiave per avviso, che vale più del preset: `HospitalUnderfunded`, `SchoolUnderfunded`, `LibraryUnderfunded`,
  `MuseumUnderfunded`, `HealthStrike`, `SchoolStrike`, `FireStrike`, `PoliceStrike`;
- valori: `VeryLow`, `Low`, `MedLow`, `MedMedLow`, `Medium`, `MedHigh`, `High`, `Urgent` oppure un numero da 0 a 100.

Un avviso compare come finestra solo se la sua priorità raggiunge la soglia del livello di difficoltà (Facile 60,
Medio 80, Difficile 100); altrimenti resta nel pannello dei consiglieri. La DLL scrive le priorità nei record Lua
degli avvisi a ogni apertura della città, e solo se sono quelli di FUN. Lo script e i testi di FUN restano invariati.
Dettagli in `docs/underfunded-notices.md`.

## Nomi delle aziende nelle query (1.14.0)

Nelle finestre query degli edifici tre token mostrano i nomi delle aziende senza Lua: `#manufacturer_name#`,
`#construction_company_name#` e `#service_company_name#`. Il nome viene da una proprietà dell'edificio, che contiene la
chiave (Type, Group, Instance) di un LTEXT: Manufacturer Name Key (`0x14ED080B`), Construction Company Name Key
(`0xF1159F61`) e Service Company Name Key (`0x295DD526`). Il nome è quindi traducibile e può contenere altri token, come
`#city#`. Senza la proprietà il nome resta vuoto. Serve sc4-query-ui-hooks. `[CompanyNames] Enabled=false` in
`SC4SIM.ini` li disattiva. Non ancora provato in gioco. Dettagli in `docs/company-names.md`.

## Finestre query degli edifici elettrici (1.15.0)

Finestre per centrali, termovalorizzatori, trasformatori e batterie con nomi delle aziende, posti di lavoro e
inquinamento, per chi gioca senza NEON. Hanno gli stessi ID delle finestre di NEON, che le sostituisce se è installato e si
carica dopo: un lotto indica una sola finestra e funziona in entrambi i casi. Le crea `tools/power-query` dalle finestre
Maxis (`CAM_Power_Query.dat` e un `CAM_Power_Query_Locale_<codice>.dat` per lingua; le traduzioni sono automatiche). Serve
sc4-query-ui-hooks. Non ancora provate in gioco. Dettagli in `docs/power-query.md`.

## Advanced Water Management (1.2.0)

Porting nel SC4SIM.dll di [sc4-advanced-water-management](https://github.com/0xC0000054/sc4-advanced-water-management)
di null 45 (licenza MIT, `src/water/LICENSE-sc4-advanced-water-management.txt`).

* **Finestra di query**: il misuratore di efficienza degli edifici idrici mostra l'efficienza reale; una pompa di
  acqua dolce o salata che non produce niente (troppo lontana dall'acqua) mostra 0%.
* **Tooltip al passaggio del mouse**, con [sc4-query-ui-hooks](https://github.com/0xC0000054/sc4-query-ui-hooks):
  lo stesso misuratore e il messaggio di chiusura per inquinamento.
* **Controllo mensile**: una notifica al mese se una pompa di acqua dolce o salata non produce niente (testi in
  `CAM_Locale_en.dat` del SIM).
* **Trucco `ScanPumps`**: lo stesso controllo a richiesta.

Differenze dall'originale: log in `SC4SIM.log`, interruttore `[AdvancedWaterManagement] Enabled` in `SC4SIM.ini`,
hook installato a PostAppInit, niente Windows Implementation Library. Se è caricata anche
`AdvancedWaterManagement.dll`, il SIM lascia la gestione dell'acqua a quella: va tolta dal pacchetto del SIM.

Il director del SIM si iscrive una sola volta ai messaggi (apertura e chiusura città, nuovo mese, trucchi) e li passa
ai moduli.

## Installazione

`SC4SIM.dll` e `SC4SIM.ini` nella cartella Plugins (lo stesso livello). Il file INI è facoltativo.

## Compilare

Visual Studio 2022 o successivo, workload "Sviluppo di applicazioni desktop con C++".
Aprire `SC4SIM.sln`, configurazione **Release | x86** (l'unica), Compila. La DLL è in `bin\Release\SC4SIM.dll`:
va nella cartella Plugins. In alternativa: `cmake -S . -B build -A Win32` e `cmake --build build --config Release`.

Runtime statico: i giocatori non devono installare il Visual C++ Redistributable. Dipendenze nel progetto:
`vendor/gzcom-dll` (il gzcom-dll di [SC4SDK](https://github.com/SC4SDK/gzcom-dll) come submodule git, LGPL),
`vendor/mINI` (MIT) e `version.lib` di Windows. Clonare con `git clone --recursive`, oppure eseguire
`git submodule update --init --remote` (anche per aggiornare l'SDK all'ultimo commit).
Gli hook dei tralicci usano assembly inline x86 MSVC: serve il compilatore Microsoft (non MinGW o clang).
