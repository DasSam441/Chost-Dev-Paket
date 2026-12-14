# C-Host-Adressen eines Nutzerkontos abrufen

Eine zertifizierte Zeitnahme kann die LAN- und HTTPS-Adressen der C-Hosts des aktuell angemeldeten SilentServer-Nutzers anzeigen. Der Nutzer meldet sich einmal für die Sitzung über SilentServer an. Alle bereits seinem Portal-Konto zugeordneten C-Hosts erscheinen automatisch.

## Backend-Endpunkt

`POST https://silentserver.eu:47890/chost/api/v1/operators/timing-host` erwartet JSON mit `Content-Type: application/json`. Das Backend verwendet bei jedem Aufruf das gültige C-Host-Betreiberzertifikat für mTLS und prüft das Serverzertifikat für `silentserver.eu`. Betreiberzertifikat, privater Schlüssel, PKCE-Verifier und Zugriffstoken bleiben im Backend. Der Dienst unterstützt kein Browser-CORS.

### 1. Anmeldung starten

Erzeugt einen zufälligen `state` sowie einen zufälligen PKCE-Verifier im Backend und bindet beide an die laufende Sitzung des Nutzers in der Zeitnahme. `codeChallenge` ist der Base64url-kodierte SHA-256-Hash des Verifiers ohne Füllzeichen. `state` enthält 32 bis 128 Zeichen aus `A–Z a–z 0–9 _ -`. Der Verifier enthält 43 bis 128 Zeichen aus `A–Z a–z 0–9 . _ ~ -`.

```json
{
  "schema": 1,
  "action": "start",
  "redirectUri": "https://zeitnahme.example/silentserver/callback",
  "state": "32-oder-mehr-zufaellige-Zeichen-im-State",
  "codeChallenge": "E9Melhoa2OwvFrEMTJguCHaoeK1t8URWbuGJSstw-cM"
}
```

`redirectUri` ist die vollständige HTTPS-Adresse eures Backends in kanonischer URL-Form. Sie muss zur Herkunftsfreigabe des Betreiberzertifikats passen und darf weder ein Fragment noch die Query-Parameter `code`, `state` oder `error` enthalten. Die API antwortet mit `schema`, `loginUrl` und `expiresAt` als Unix-Zeit in Sekunden. Leitet den Browser zur `loginUrl` um.

SilentServer verwendet den vorhandenen Portal-Login und zeigt dem Nutzer an, zu welcher Zeitnahme er zurückkehrt. Nach dem Fortfahren leitet SilentServer den Browser an eure Callback-Adresse zurück. Der Redirect enthält einen automatisch übertragenen `code` und den ursprünglichen `state`. Der Nutzer muss keinen Code eingeben und kein einzelnes Gerät auswählen.

### 2. Callback abschließen

Prüft am Callback zuerst, dass `state` exakt zur laufenden Sitzung in eurer Zeitnahme passt. Tauscht den Code anschließend im Backend mit demselben Betreiber und derselben `redirectUri` ein:

```json
{
  "schema": 1,
  "action": "exchange",
  "redirectUri": "https://zeitnahme.example/silentserver/callback",
  "code": "<code aus dem Callback>",
  "codeVerifier": "<ursprünglicher PKCE-Verifier>"
}
```

Bei Erfolg liefert die API `schema`, `accessToken` und `expiresAt`. Der Anmeldestart gilt zehn Minuten. Der Callback-Code ist zwei Minuten lang einmalig einlösbar. Das Zugriffstoken ist eine Stunde gültig und bleibt an den Betreiber und die bestätigte Nutzeranmeldung gebunden. Speichert es nur im Backend in der Sitzung dieses Nutzers. Bei Ablauf kann die Zeitnahme die Anmeldung erneut starten.

### 3. Adressen anzeigen

```json
{"schema":1,"action":"list","accessToken":"<accessToken aus exchange>"}
```

```json
{
  "schema": 1,
  "hosts": [
    {
      "hostId": "0123456789abcdef0123456789abcdef",
      "url": "http://192.168.10.5/",
      "timingUrl": null
    }
  ]
}
```

`hostId` bleibt bei Adresswechseln stabil. `url` ist die lokale IPv4-Adresse als HTTP-Link oder `null`. `timingUrl` ist der bestätigte HTTPS-DNS-Link auf Port 8443 oder `null`. Ist kein C-Host dem Nutzerkonto zugeordnet, ist `hosts` leer. Entfernte C-Hosts fallen beim nächsten Abruf aus der Liste.

Der HTTPS-Link verbindet den Browser direkt mit dem C-Host für die Live-Zeitnahme.
Er setzt eine funktionierende DNS-Auflösung und dasselbe IPv6-Netzpräfix voraus.
Zum Prüfen des Geräteanschlusses dient `GET /timing/v2/info`. Die Geräteoberfläche
erreichst du über `url`. [IPv6-HTTPS-Anschluss und Grenzen](README.md#direkter-https-zugriff-über-ipv6)

Beispiel für einen Aufruf mit einem PKCS#12-fähigen curl. `request.json` enthält einen der oben beschriebenen JSON-Bodies.

```sh
curl --silent --show-error --fail-with-body --cert-type P12 --cert "$CHOST_P12" \
  --header 'Content-Type: application/json' --data-binary @request.json \
  https://silentserver.eu:47890/chost/api/v1/operators/timing-host
```

| Ergebnis | Bedeutung |
|---|---|
| TLS-Fehler | Kein akzeptiertes Betreiberzertifikat oder fehlgeschlagene Serverprüfung. |
| HTTP 400 / 415 | Eingabefelder oder Content-Type korrigieren. |
| HTTP 403 | Betreiber, Zertifikat oder Callback-Herkunft gesperrt beziehungsweise nicht zugelassen. |
| HTTP 404 `timing_host_not_found` | Code oder Sitzung ungültig, abgelaufen, bereits eingelöst oder einem anderen Betreiber zugeordnet. |
| HTTP 429 / 503 | Anfrage begrenzen beziehungsweise bei vorübergehender Störung mit Abstand erneut versuchen. |

Für Zeitnahme und Rennleitung am C-Host gilt der bestehende [Timing-v2-Ablauf](README.md).
