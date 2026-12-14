HERO4-Windows-Webcam-Experimental-v0.6
SD-Test für die HERO4 Silver mit bereits modifizierter Firmware 5.00

Ziel
In der Vorschau v0.5 funktionierte 1080p. Bei der Umschaltung auf 720p
meldete der Decoder noch die große Bildgröße. Dieser Versuch prüft die
Bildgröße im Kamerastream, bevor er ein Schlüsselbild an USB übergibt.
Für den bisherigen 1080p-Betrieb ist dieses Experiment optional.
Die Kompatibilität mit der Windows-Kamera-App und Teams ist offen.

Vorbereitung
• Vorausgesetzt sind h4cam.ko v0.2 und h4uvc v0.3. Die Datei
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
  Bisheriges h4uvc aus v0.3
  50c452d2c0edf320462c2444ab9bd54c6ca17013bfa7330007c62e0bf2d57c72
  Bei Abweichung abbrechen. Groß- und Kleinschreibung ist egal.

Installation
1. Nur h4/h4uvc aus dem entpackten Testpaket in den vorhandenen Ordner h4
   auf der SD-Karte kopieren und die alte Datei ersetzen. Der Dateiname
   h4uvc hat keine Endung. Keine Ordner ersetzen. Auf dem PC nichts starten.
2. Prüfsumme für h4uvc auf der Karte erneut prüfen. Erwartet wird
   c665281a6d6feecd5cb0ab6d4d15dd23b9539066bb098dc3aed7f258fe510549
3. Karte sicher auswerfen. Karte und Akku einsetzen und ohne USB starten.

Test mit dem vorhandenen Windows-Programm HERO4-Live.exe v0.5
1. Alle Kamera-Apps, Teams und OBS beenden. Nach dem Einschalten 60 Sekunden
   warten, Kamera direkt per USB anschließen, weitere 25 Sekunden warten.
2. In HERO4-Live.exe 1080p wählen. Etwa 30 Sekunden das Bild beobachten.
   Das Fenster schließen und warten, bis es verschwunden ist. Bei Ausfall
   beenden und die gesicherte Version wiederherstellen.
3. USB angeschlossen lassen. Etwa 5 Sekunden warten. Dieselbe EXE nochmals
   öffnen, 720p wählen und bis zu 30 Sekunden beobachten. Bei ausbleibendem
   Bild oder Fehler das Fenster schließen. Keine schnellen Wechsel oder
   gleichzeitigen Zugriffe mehrerer Programme.
4. Zum Schluss 15 Sekunden warten, USB trennen und normal ausschalten.
   Die zwei HERO4-Live-*.txt neben der EXE und h4/uvc/h4uvc.log sowie
   h4/uvc/kernel.log von der Karte vor dem nächsten Start sichern.
   Bitte das sichtbare Ergebnis zu beiden Auflösungen notieren.
   Keine persönlichen Daten oder Protokolle öffentlich hochladen.

Rückbau
USB trennen, Kamera normal ausschalten, Schreibende abwarten, Akku
herausnehmen. Nur die gesicherte Datei h4/h4uvc aus v0.3 zurückkopieren.
Die Prüfsumme von v0.3 kontrollieren, Karte sicher auswerfen und erneut
ohne USB starten. Ohne Karte lässt sich der reine SD-Start umgehen.

Falls die Sicherung fehlt, ist das frühere Paket hier verfügbar.
https://github.com/sgmaethor-hub/hero4-webcam-silver/releases/tag/windows-webcam-experimental-v0.3
