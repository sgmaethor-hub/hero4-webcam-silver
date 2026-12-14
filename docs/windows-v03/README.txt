HERO4-Windows-Webcam-Experimental-v0.3
Ergänzung für v0.2 auf der SD-Karte, HERO4 Silver mit modifizierter Firmware 5.00

Ziel
Nach einer USB-Trennung kann die kamerainterne Vorschau ausfallen.
Diese Version erkennt einen erneuten Wechsel in Kameramodus 7 und
protokolliert den Weg der Videodaten. Die Funktion mit Teams und der
Windows-Kamera-App ist offen. Die Formate und der UVC-Treiber bleiben gleich.

Vorbereitung
• Dieses Paket setzt v0.2 mit installiertem h4/h4cam.ko voraus. Die Datei
  h4cam.ko bleibt auf der Karte. Kein Firmwareupdate, kein neuer Treiber.
• USB abziehen, Kamera normal ausschalten, Schreibende abwarten, Akku
  herausnehmen. Karte im Kartenleser öffnen. h4.sh und den Ordner h4
  einschließlich Logs auf dem PC sichern. Die Sicherung prüfen.
• Keine Installation im internen Speicher. Bei h4/install, h4/uninstall,
  h4/shell, h4/ether_only oder UPDATE mit Firmwaredaten nicht starten.
  h4/res mit 8 und h4/debug unverändert lassen. Nur am eigenen PC testen.
• ZIP auf dem PC entpacken. Im Explorer Dateinamenerweiterungen einblenden.
  Im Ordner h4 auf der Karte in die Adresszeile powershell eingeben und
  die Eingabetaste drücken. Die folgenden Befehle lesen nur die Prüfsummen.

    (Get-FileHash .\h4cam.ko -Algorithm SHA256).Hash
    (Get-FileHash .\h4uvc -Algorithm SHA256).Hash

  h4cam.ko aus v0.2
  3e3aad79c485823cb375795da766dc2be3686388545d68e4b6d26faaeba1aa66
  Bisheriges h4uvc aus v1.3.0
  49696f086277ac2ef9b7b6a7f765a6149c2064ed8f5ae59b2e04b240cfede40d
  Bei Abweichung abbrechen. Groß- und Kleinschreibung ist egal.

Installation
1. Nur h4/h4uvc aus dem entpackten Testpaket in den vorhandenen Ordner h4
   auf der SD-Karte kopieren und die alte Datei ersetzen. Der Dateiname
   h4uvc hat keine Endung. Keine Ordner ersetzen. Auf dem PC nichts starten.
2. Prüfsumme für h4uvc auf der Karte erneut prüfen. Erwartet wird
   50c452d2c0edf320462c2444ab9bd54c6ca17013bfa7330007c62e0bf2d57c72
3. Karte sicher auswerfen. Karte und Akku einsetzen und ohne USB starten.

Testablauf
1. Teams und andere Kamera-Apps vollständig beenden. Nach dem Einschalten
   60 Sekunden warten. Kamera direkt am PC anschließen, 25 Sekunden warten.
2. Windows-Kamera öffnen und zur GoPro wechseln. Ergebnis oder Fehlercode
   notieren. 20 Sekunden warten und die App vollständig schließen.
3. Nur bei normal reagierender Kamera das USB-Kabel einmal für 5 Sekunden
   abziehen, Kamera mit Akku eingeschaltet lassen. Wieder anschließen,
   25 Sekunden warten. Denselben Test mit der Kamera-App wiederholen.
4. App schließen, 15 Sekunden warten. USB trennen, Kamera normal ausschalten
   und vor dem nächsten Start den ganzen Ordner h4/uvc sowie h4_usb.log
   und h4.log sichern. Ergebnis vor und nach dem Wiederanschließen notieren.
   Keine persönlichen Daten oder Protokolle öffentlich ins Repository laden.

Rückbau auf v0.2
Bei Problemen USB trennen, normal ausschalten, Schreibende abwarten und
den Akku herausnehmen. Gesichertes h4/h4uvc zurückkopieren. Prüfsumme des
Originals kontrollieren, Karte sicher auswerfen und kalt starten. h4cam.ko
bleibt unverändert. Ohne Karte lässt sich der reine SD-Start umgehen.
