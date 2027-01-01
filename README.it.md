# Guida per sviluppatori C-Host – Italiano

## IPv6 dopo la riconnessione Wi-Fi nella versione 0.2.190 (sequenza 392)

Se IPv6 era attivo, C-Host lo richiede di nuovo quando ripristina l’interfaccia Wi-Fi. IPv4 può funzionare prima che sia disponibile un indirizzo IPv6 globale. Se l’indirizzo cambia, recupera di nuovo l’elenco degli host e usa la `timingUrl` aggiornata. L’API resta invariata. [Prove in tedesco](PRUEFSTAND.md)

## Audio e abitacolo del pilota nella versione 0.2.190

Le nuove impostazioni audio e l’abitacolo espandibile usano i dati di gara già disponibili nel browser. L’API di cronometraggio esterno resta invariata. [Risultati delle prove in tedesco](PRUEFSTAND.md)

## Riconnessione Wi-Fi nella versione 0.2.189

Se l’host perde l’indirizzo IPv4 mentre è ancora connesso al Wi-Fi, lo richiede di nuovo dopo otto secondi. Dopo 20 secondi complessivi senza indirizzo, prova a riconnettersi al Wi-Fi. L’API di cronometraggio resta invariata. [Risultati delle prove in tedesco](PRUEFSTAND.md)

## Ottenere l’indirizzo HTTPS di un C-Host tramite l’account

Il certificato P12 identifica il tuo sito presso SilentServer. L’utente accede
a SilentServer tramite Discord, Google o un altro metodo disponibile con
l’account a cui è associato il dispositivo in **Meine Hosts**. Accedere al tuo
sito tramite Discord non basta. Non è prevista la ricerca per ID Discord.

Il tuo server invia `start`, `exchange` e `list` tramite TLS reciproco a
`POST https://silentserver.eu:47890/chost/api/v1/operators/timing-host`
e conserva il token. L’utente sceglie un `hostId` dall’elenco aggiornato.
Passa il relativo `timingUrl` completo a `ChostClient`.
L’[esempio per il browser](timing-address.mjs) ripete la richiesta in caso
di errori temporanei o se l’indirizzo HTTPS è ancora in attesa. Non ricavarlo
da `url` e non cambiare dispositivo se quello selezionato scompare.
[Accesso ed esempi JSON in tedesco](HOST-VERKNUEPFUNG.md)

## Aiuti alla guida nelle sfide · 0.2.188

Controlla che `features` nella risposta di `GET /timing/v2/info` includa `own-driving-settings-control-v1`. Attiva il cronometraggio esterno e usa `timing.read` e `race.control` sull’host principale. Per una sfida senza assistenza alla sterzata e alla frenata, applica queste impostazioni **prima che entrino i piloti**.

```js
if (!host.info.features?.includes('own-driving-settings-control-v1')) {
  throw Error('È richiesto C-Host 0.2.188 o successivo');
}
const before = await host.acquire();
if (!before.canConfigure) throw Error('Attendi che la lobby sia vuota');
const state = await host.configure({
  driving: {allowOwnDrivingSettings: false, steeringAssist: 0, brakeAssist: 0}
}, before.revision);
const driving = state.configuration.driving;
if (driving.allowOwnDrivingSettings !== false ||
    driving.steeringAssist !== 0 || driving.brakeAssist !== 0) {
  throw Error('Verifica gli aiuti prima della partenza');
}
```

Leggi `configuration.driving.allowOwnDrivingSettings` nella risposta di `director`. Il valore di fabbrica `false` impone le impostazioni dell’host, inclusi gli aiuti attivi. Usa `true` per consentire le impostazioni individuali. Sono ammessi solo valori booleani JSON. I campi omessi mantengono il proprio valore. L’impostazione resta memorizzata dopo il riavvio e il rilascio del controllo. Se ci sono piloti, attendi o passa `{defer: true}` come terzo argomento. Una modifica in coda non è ancora attiva. Ricontrolla la revisione e i valori prima della partenza.

Nel profilo di `clients`, `reportedSettings` contiene i dati originali o `null`. Verifica `effectiveSettings` e `settingsAuthority`. Se è consentita ed è stata ricevuta una configurazione individuale valida, compare `driver`. Negli altri casi valgono le impostazioni dell’host (`host`). Il file locale della gara riporta gli aiuti individuali alla sterzata e alla frenata in `effectiveDrivingAssists`. La firma `signed-results-v1` non copre né il permesso né gli aiuti.

Le versioni 0.2.169–0.2.187 omettono il campo se disattivato. Solo il proprietario può modificarlo sull’host. Una modifica a distanza restituisce `403 own_driving_settings_read_only`. Ometti il campo nelle versioni precedenti. [Dettagli in tedesco](README.md#fahrhilfen-für-challenges-ab-02188) · [Prove](PRUEFSTAND.md)

## Semaforo Wi-Fi tramite unicast UDP · 0.2.187

[Protocollo completo in tedesco](WLAN-STARTAMPEL.md) · [Ricevitore ESP32](ChostAmpel/ChostAmpel.ino)

Salva un indirizzo IPv4 in **Cronometraggio → WLAN-Startampel** (`/track-light`). L’host invia un oggetto JSON per datagramma alla porta UDP `5017` nella stessa sottorete locale fidata. I comandi sono `prepare`, `red`, `yellow`, `green` e `off`. La prova dei colori inizia dopo la conferma della preparazione.

```json
{"type":"chost.light","v":1,"boot":123,"seq":1,"color":"prepare","time":1800000000}
```

Rispondi dalla porta `5017` all’indirizzo IP e alla porta di origine del mittente. Copia `boot` e `seq`. Invia `stage: 3` quando il ricevitore è pronto o ha applicato il comando, oppure `stage: 4` in caso di errore. Per un duplicato ripeti la risposta senza eseguire di nuovo il comando. L’host può ripetere l’invio dopo 100 e 200 ms. Il campo `time` indica il tempo Unix in secondi. Usa `boot` e `seq` per l’ordine. Questo canale non include dati dei piloti o dei giri.

```json
{"type":"chost.ack","v":1,"boot":123,"seq":1,"stage":3}
```

**Novità della versione 0.2.188** · [Quattro destinazioni Wi-Fi per semafori e display con esempi di Race Monitor e Live Events in tedesco](WLAN-UNICAST.md)

## Cronometraggio con C-Host 0.2.187

Se si seleziona la partenza automatica sull’host, la direzione gara esterna continua a indicare `configuration.race.mode = "race"`. La preparazione della partenza inizia appena tutti i piloti presenti sono pronti. Basta un pilota. La conferma della vettura resta obbligatoria.

Leggi lo stato attuale prima di autorizzare la partenza. Se `canReady=false`, non inviare `ready`. Per modificare solo il numero di giri, ometti `mode` dalla richiesta di configurazione. Se invii `mode: "race"`, torni all’autorizzazione manuale. Puoi scegliere `mode: "automatic"` solo sull’host locale.

## Cronometraggio con C-Host 0.2.186

[Test in tedesco](PRUEFSTAND.md) · [Modulo per il browser](chost-client.mjs) · [Specifica N-016 in tedesco](N-016-BETREIBER-RENNLEITUNG.md)

L’interfaccia continua a usare **chost-timing v2**. Il modulo per il browser e l’esempio di backend restano compatibili.

- **Gara.** Mantieni l’ordine di partenza fino al primo giro valido. Il passaggio con `lap: 0` fissa il riferimento cronometrico. Né quel passaggio né un cambio di `trackPosition` contano come giro.
- **Allenamento.** Vale il giro valido più veloce, inclusa la penalità di quel giro. A parità di tempo decide la posizione di partenza. I piloti senza giri validi sono esclusi dal risultato dell’allenamento.
- **Correzioni.** Quando arriva `lap-correction`, sostituisci la misurazione indicata da `measurementId` e conta il giro una sola volta. Usa `results[].position` dell’ultimo risultato finale verificato della stessa sessione. `bestMs` è il miglior tempo senza penalità. Non aggiungere a quel tempo la somma delle penalità.
- **Limiti.** Un giro valido può durare da 1 a 86.400.000 ms. L’host conserva fino a 1.024 registrazioni di giro per pilota.

Per esempio, un giro di 8.000 ms con 500 ms di penalità vale 8.500 ms. Vince un giro senza penalità di 8.300 ms. Ordinare solo per `bestMs` può invertire la classifica.

## Novità della versione 0.2.171

### Cosa deve modificare Hybrid Club

C-Host 0.2.171 segnala `busy` al cronometraggio esterno. Per aprire la lobby
appena possibile, aggiorna [chost-client.mjs](chost-client.mjs) e sostituisci
`await host.openLobby();` nel gestore del pulsante di apertura con questa riga.

```js
await host.openLobbyWhenReady();
```

Usa il client già connesso con `race.control`. Il modulo apre subito la
lobby se possibile. Dopo un `503 busy` confermato riprova sulla stessa
connessione, per impostazione predefinita fino a 45 secondi. Disabilita il
pulsante durante l’attesa. Per mostrare un avviso puoi usare `onBusy`.

**`stop.abort()` è facoltativo.** Usalo solo se vuoi offrire il pulsante
«Annulla attesa». Interrompe i tentativi successivi e lascia invariati
la connessione, la lobby e la gara. Una richiesta già inviata può ancora
aprire la lobby. Controlla poi lo stato della lobby.
[Esempio facoltativo in tedesco](README.md#optional-warten-abbrechen)

**Dopo la gara**, mostra «In attesa dei piloti» solo quando il dispositivo
conferma che la lobby è aperta. Se una lettura fallisce dopo `closeLobby()`,
[«Riprova» deve riprendere l’operazione interrotta](#riaprire-la-lobby-dopo-la-gara).
Riconnettendosi con `timing.read`, la lobby rimane chiusa.

### Una connessione condivisa

**Usa una sola connessione in diretta per C-Host nella tua applicazione di cronometraggio.**
Condividi un unico `ChostClient` tra le viste. Chiama `connect()` una
sola volta, condividi la promessa in attesa ed esegui `followEvents()`
una sola volta. Se ci sono più schede, solo una gestisce la connessione.
Invia i comandi di gara tramite lo stesso client. Non aprire un secondo
canale e non avviare altre richieste di eventi in parallelo.
`followEvents()` gestisce la riconnessione. Prima di aprire un nuovo
canale, interrompi quello attivo e attendi che termini. `release()`
rilascia solo la direzione gara. `connectArchive()` sostituisce la
sessione in diretta del client.

Mantieni la connessione tra i tentativi e durante `busy`. Disabilita
l’apertura finché `busy` è vero in `await host.lobbyStatus()`. Prima di
riattivare la partenza o la ripetizione, leggi `await host.state()` e
controlla `lobbyOpen`, `canReady`, `hostReady` e `canRestart`. Consenti
la revoca di un’autorizzazione già concessa. Solo `openLobbyWhenReady()`
ritenta automaticamente l’apertura. Non ripetere comandi di partenza o
riavvio su una gara successiva. Il C-Host dà priorità ai risultati firmati
e trasferisce le sessioni a NanoTimer in background.
[Modulo per il browser](chost-client.mjs) · [Prove con il C5](PRUEFSTAND.md)

La vista locale `/kiosk` mostra velocità, giri, miglior tempo e batteria delle postazioni del museo. Non richiede una seconda sessione di cronometraggio.

ESP32-C5 con protocollo **chost-timing v2**. Il canale in diretta richiede il firmware **0.2.95**. [Programma di installazione USB](https://silentserver.eu/chost/)

Dalla versione **0.2.110** si può attivare **Manufacturer Tags** sull’ESP32.
Il cronometraggio esterno e via Bluetooth ricevono lo stesso identificativo
generato per pilota e produttore. Controlla `info.manufacturerTags`.
[Campi e recupero](README.md#manufacturer-tags-ab-02110)

## Collegare il cronometraggio

1. Collega l’ESP32 e i telefoni con l’app Carrera alla stessa rete locale. Sull’ESP32 scegli **Betriebsmodus → Externe Zeitnahme**. Scegli il dispositivo associato per usare HTTPS oppure inserisci un indirizzo HTTP locale come `http://chost-beispiel.local`.
2. Installa sul server dell’applicazione il file P12 del fornitore, protetto da password. Conserva la password e la chiave privata sul server. Prima di richiedere un’autorizzazione controlla la sessione, la richiesta e il ruolo dell’utente nella direzione gara. [Gestione dei fornitori](https://silentserver.eu/chost/operators/)
3. Pubblica l’applicazione web via HTTPS. Importa [chost-client.mjs](chost-client.mjs) e configura la funzione che chiama il servizio di autorizzazione del tuo server. [Esempio in PHP](backend-example.php)
4. Verifica l’identità dell’ESP32 al primo collegamento. Se attiva, chiedi all’utente la password dell’host. Consenti al browser l’accesso alla rete locale quando richiesto.

Il server usa TLS reciproco per ottenere un’autorizzazione legata al browser, all’ESP32, all’origine del sito e ai permessi. L’autorizzazione vale 60 secondi e apre un canale locale cifrato. Dati e comandi viaggiano direttamente tra il browser e l’ESP32. [Servizio di autorizzazione](https://silentserver.eu:47890/chost/api/v1/operators/grant)

Da C-Host **0.2.168**, usa l’URL completo `timingUrl` dell’elenco degli
host collegati per il cronometraggio in diretta via HTTPS. Il browser si
collega al C-Host sulla porta 8443 nella stessa sottorete IPv6. Verifica
`/timing/v2/info`. Per l’interfaccia del dispositivo
e l’archivio delle gare usa l’indirizzo IPv4 locale con HTTP.
[Collegamento diretto via HTTPS](README.md#direkter-https-zugriff-über-ipv6)

## Dati e direzione gara

- **timing.read** consente di leggere **snapshot()**, l’orologio monotono, i dati dei piloti, le versioni dell’app, le auto, gli assetti ricevuti, i giri, le penalità, i settori, l’ultima posizione comunicata e le fasi del semaforo. I dati assenti nei messaggi dell’app possono mancare o essere nulli.
- **race.control** consente anche **acquire()**, **configure()**, **ready()** e **finish()**. A sala inattiva si possono modificare formato di gara, partenza comune o individuale, giri o durata, semaforo, tipo e nome del tracciato, tempo minimo sul giro, numero di bersagli, codice dei moduli, settori, aiuti alla guida, pneumatici, carburante, penalità e boost. Usa la revisione attuale per ogni modifica. Per autorizzare la partenza e concludere la gara serve anche l’identificativo della sessione.
- Dalla versione 0.2.92, una sessione certificata con permesso di controllo può creare, raggiungere e lasciare una sala con `createRoom()`, `joinRoom(invitation)` e `leaveRoom()`. Consulta `roomStatus()` fino alla conferma della connessione diretta e cifrata. Il cronometraggio si collega all’host che ha creato la sala. [API delle sale](README.md#gemeinsam-fahren).
- Dalla versione 0.2.93, `info.ipAddress` indica l’indirizzo IPv4 sulla rete Wi-Fi. Le sessioni certificate con permesso di controllo possono cambiare modalità dell’ESP con `setOperatingMode(mode)`. Il formato gara si imposta con `configure({race: ...}, revision)`. [Modalità dell’ESP](README.md#esp-betriebsmodus).
- Rete Wi-Fi, password dell’host, audio, Discord e firmware si configurano localmente.

Dalla versione **0.2.129**, una sessione con `race.control` può controllare
la lobby Carrera locale sull’host che ha creato la stanza con `lobbyStatus()`,
`openLobby()` e `closeLobby()`. La chiusura scollega i piloti locali e termina
la gara attiva. Dalla versione 0.2.149 la stanza online rimane attiva. Per
lasciarla usa `leaveRoom()`. La partenza manuale usa `ready()`.
[API della lobby](README.md#lokale-carrera-lobby-ab-02129)

In `openLobbyWhenReady()`, `signal` e `onBusy` sono facoltativi.
Il primo `503 busy` confermato attiva `onBusy`. Ogni tentativo usa una nuova
sequenza dopo 250 ms, poi 500 ms e infine ogni secondo per un massimo di
45 secondi. Le chiamate simultanee condividono il primo tentativo. Chiudere
la lobby, cedere il controllo o annullare interrompe i tentativi successivi.
I conflitti `director_busy` e `lobby_busy` richiedono un intervento.
`openLobby()` segnala il rifiuto confermato con `ChostError`. Usare
`retryPending()` solo per una risposta non confermata. Il nuovo firmware
include anche `busy` in `lobbyStatus()`.

Dalla versione **0.2.133**, ogni pilota può partire individualmente quando la
sua app Carrera conferma che l’auto è pronta. L’evento `driver-started` indica la
partenza. I piloti che stanno ancora collegando l’auto possono partire in seguito.

Dalla versione **0.2.130**, `vehicleCatalog(playerId)` permette al cronometraggio
certificato di leggere le auto segnalate da un account Carrera connesso.
Il C-Host non salva il catalogo in modo permanente. `vehicleInstanceId`
distingue le singole auto anche quando sono dello stesso modello.
[API dei veicoli](README.md#fahrzeugabfrage-nach-carrera-benutzer-id-ab-02130)

In modalità autonoma, `info.roomControlAvailable` è falso e il C-Host indica
`mode_inactive`. NanoTimer legge lo stato della stanza online con
`roomStatus()` in modalità di cronometraggio esterno.
[NanoTimer e modalità autonoma](README.md#nanotimer-lobby-und-standalone)

Per le gare salvate, usa `connectArchive()`, `listArchive()` e `readArchive()`
con una sessione di archivio autorizzata. Funziona anche in modalità autonoma.
Il C-Host ha bisogno di internet per recuperare le gare già sincronizzate
nell’archivio NanoTimer.
[API dell’archivio](README.md#gespeicherte-läufe-vom-c-host-lesen)

Dalla versione 0.2.148 la verifica sperimentale della distanza sui tracciati
liberi può influire sui giri validi. [Impostazioni del tracciato](README.md#konfigurationsfelder)

Al riavvio della lobby, attendi l’evento in diretta `race-state` con
`data.state: "loading"` per identificare la nuova gara tramite
`record.sessionId`. Applica ogni risultato tardivo solo alla gara
corrispondente. Il `sessionId` della direzione gara e `revision` servono per i
comandi. [Identificatori e risultati tardivi](README.md#laufzuordnung-nach-einem-lobby-neustart)

## Ripetere la sessione in corso

Con `session-restart-v1` e la direzione gara riservata tramite
`race.control`, usa lo stato visualizzato. Se `state.canRestart` è vero,
chiama `await host.restartSession(state.revision, state.sessionId)`.
Il dispositivo conserva il risultato, archivia la sessione come di consueto
e lascia aperta la lobby con le stesse impostazioni. I piloti rientrano
dall’app Carrera. La risposta include `endedSessionId` e `lobbyOpen`.
In caso di `503 busy`, controlla sessione e configurazione prima di
riprovare. Non ripetere il comando su una nuova gara.

## Riaprire la lobby dopo la gara

**Mostra «In attesa dei piloti» solo quando il C-Host conferma che la lobby
è aperta.** Una lobby chiusa rimane tale anche dopo il riavvio del dispositivo.
Con `timing.read` ricevi i dati del cronometraggio. Per consultare
`lobbyStatus()` e aprire la lobby serve anche `race.control`.

Con `session-restart-v1` e `canRestart=true`, usa
[`restartSession()`](#ripetere-la-sessione-in-corso). Se la risposta conferma
`lobbyOpen=true`, i piloti possono rientrare. Se `canRestart=false`, rileggi
lo stato. Evita di chiudere la lobby per precauzione. `closeLobby()`
disconnette tutti i piloti.

Supponiamo che tu abbia chiuso la lobby per la gara successiva e che
`snapshot()` restituisca un `503 busy` confermato prima della chiamata a
`openLobbyWhenReady()`. Anche se riprendi a ricevere dati, la lobby rimane
chiusa. Mostra «Lobby chiusa – riprova».

### Come deve funzionare il pulsante «Riprova»

1. **Verifica la richiesta in sospeso.** Mantieni lo stesso client. Se
   `host.pending` contiene una richiesta, esegui prima `await host.retryPending()`.
   Finché manca la risposta, mostra «Stato della lobby sconosciuto» e non
   inviare altri comandi. Un errore HTTP o un avviso `busy` sulla pagina del
   dispositivo non indica se il comando è riuscito. Un `503 busy` confermato
   nella risposta decifrata conclude la richiesta. In questo caso,
   non chiamare `retryPending()`.
2. **Controlla che il comando sia ancora valido.** Leggi `await host.lobbyStatus()`
   e `await host.state()`. Confronta il dispositivo, `bootId`, il `sessionId`
   della direzione gara e `revision` con i valori previsti. Se qualcosa è
   cambiato, un altro operatore ha il controllo o la sessione è incerta,
   mostra lo stato attuale e chiedi una nuova decisione. Rispetta una
   chiusura intenzionale.
3. **Riprendi dal passaggio non riuscito.** Ripeti le letture ancora necessarie,
   come `snapshot()`. Se una lettura necessaria fallisce di nuovo, mostra
   l’errore e fermati. Verifica `canConfigure` prima di modificare le impostazioni.
   Se la lobby è già aperta, salta l’apertura. Se è chiusa e l’utente vuole
   ancora aprirla, chiama `await host.openLobbyWhenReady()`. Solo questa
   chiamata ritenta automaticamente l’apertura dopo un `503 busy` confermato.
4. **Conferma l’apertura.** Prima di invitare i piloti a rientrare, attendi
   `open=true` nella risposta della lobby oppure `lobbyOpen=true` nello
   stato attuale della gara. Se l’attesa viene annullata o scade, verifica
   le eventuali richieste in sospeso e rileggi lo stato. Se la lobby è ancora
   chiusa, proponi «Riprova».

**L’autorizzazione alla partenza manuale è un’azione separata.** Con la
direzione gara riservata, leggi `const state = await host.state()` subito
prima di autorizzare la partenza. Invia
`await host.ready(true, state.revision, state.sessionId)` solo per la gara
scelta e solo se vale `state.lobbyOpen && state.canReady && !state.hostReady`.
Se `canReady=false`, mantieni disabilitata l’autorizzazione anche dopo la
scadenza del tempo di attesa. Non ripetere mai un vecchio comando di partenza.

## Bandiera gialla e semaforo di ripartenza

Durante la gara, seleziona **Bandiera gialla** o **Revoca la bandiera gialla**
nel **Monitor di gara**. Per una stanza online, usa il monitor dell’host che
ha creato la stanza.

Dal firmware **0.2.133**, a lobby vuota puoi attivare **Semaforo di ripartenza
dopo la bandiera gialla** nelle **Impostazioni di gara**. Per impostazione
predefinita, la fase gialla termina appena revochi la bandiera. Con il
semaforo attivo, l’app Carrera lo mostra e la fase gialla termina al verde.
Il cronometro di gara continua a scorrere.

La direzione di gara esterna può impostare `race.yellowRestartLights` con
`configure()`. L’evento `yellow-flag` indica `active: true` e
`restarting: true` durante la ripartenza, poi `active: false` al verde.

Dal firmware **0.2.139**, `setYellowFlag(true, revision, sessionId)` attiva la
bandiera. Usa `setYellowFlag(false, revision, sessionId, {restartLights: true})`
per revocarla con il semaforo, oppure passa `false` in `restartLights` per
revocarla subito. Se ometti `restartLights`, si applica l’impostazione salvata.
Il comando richiede `race.control`, la prenotazione della direzione di gara e
il cronometro di gara attivo sull’host che ha creato la stanza. [Riferimento](README.md#gelbe-flagge-über-die-externe-zeitnahme-ab-02139)

## Esempio di lettura

    const liveView = new AbortController();
    await host.followEvents({
      signal: liveView.signal,
      onSnapshot: applySnapshot,
      onLapPreview: showPendingLap,
      onBatch: applyEvents,
      onGap: reportGap
    });

Dal firmware 0.2.95, l’ESP32 invia le misurazioni in tempo reale attraverso il canale locale cifrato. Il modulo si riconnette con l’ultimo cursore applicato e recupera i dati persistenti ancora disponibili. Usa un `AbortController` per `liveView` e annullalo quando chiudi la vista. I client esistenti possono ancora usare `events()`. Elimina i duplicati per ID del record o, per gli eventi in diretta, per ID di avvio e sequenza. Sostituisci le posizioni solo se ricevi un elenco. [Protocollo in tedesco](README.md#verschlüsselter-live-kanal-ab-0295)

Dal firmware 0.2.137, i nomi del club, della lobby, dell’account e dell’auto dell’host virtuale si modificano nelle impostazioni locali dell’ESP. `state()` restituisce i valori salvati. Se `configure` propone un nome diverso, restituisce `403 host_names_read_only`.

Dal firmware 0.2.138, `configure({externalLobbyName: 'Gara del club'}, revision)` salva un nome della lobby per il cronometraggio esterno. Una stringa vuota seleziona il nome locale. La modalità autonoma usa il nome locale. `state().activeLobbyName` indica il nome attivo.

Dalla versione **0.2.101**, le voci di `positions` e il `profile` restituito da `clients` possono includere `pitLane: {kind, lane}`. I valori di `kind` sono 0 per nessuna occupazione, 1 per avvicinamento e 2 per ingresso nella corsia box. `lane` è il valore intero inviato dall’app Carrera. Il campo compare dopo la prima segnalazione nella connessione corrente.

Dal firmware 0.2.97, `onLapPreview({id, record})` mostra il giro prima della scrittura nella memoria flash. Un record nullo rimuove l’anteprima. Usa il record confermato di `onBatch` con lo stesso ID per la classifica e l’archivio.

Dal firmware 0.2.96 l’ESP32 firma i risultati finali e le correzioni con la propria chiave. Il canale verifica automaticamente la firma. Per i risultati archiviati usa `host.verifyResult(record)` oppure il verificatore offline con la chiave pubblica confermata. [Protocol](README.md#signierte-abschlussergebnisse-ab-0296).

Nella configurazione gli indici dei settori partono da 1. Nelle posizioni e nello **snapshot** partono da 0. La pista libera non usa un codice dei moduli o punti di settore legati ai moduli. Con più bersagli i rilevamenti vengono raggruppati. I tempi sul giro hanno precisione al millisecondo. La posizione rappresenta l’ultimo dato ricevuto dall’app.

Su un ESP32-C5 sono stati verificati l’accesso con certificato, i permessi, le modifiche, la lettura e la creazione di una sala dalla pagina dell’host. La trasmissione dei dati è stata verificata anche con test automatici. Questa verifica non comprende una gara reale con due ESP32. [Riferimento del protocollo in tedesco](README.md) · [Rapporto di prova in tedesco](PRUEFSTAND.md)

## Download delle sessioni protette

L'ESP scarica un file `.chost` firmato e cifrato senza richiedere un destinatario. Il provider può aprirlo con qualsiasi certificato operatore PKCS#12 valido, anche se è stato emesso dopo il download. Dopo che l'ESP ha salvato la chiave pubblica di esportazione, i file locali si possono scaricare anche dopo un riavvio senza Internet.

Il backend usa `chost_unlock_protected_run` da `backend-example.php` con il proprio PKCS#12 e `openProtectedRun(bytes, { unlock, expectedDeviceKeyId })` da `chost-client.mjs` per verificare e decifrare. Per un host noto, usa l'identificativo della chiave del profilo autenticato. Mantieni il certificato e la chiave di decifratura sul backend. Verificato su C5 con firmware locale 0.2.123.
