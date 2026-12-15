HERO4 Windows MJPEG-Test v0.8 · Vergleich ohne USB-Mikrofon

Voraussetzung ist die bereits laufende MJPEG-Testversion v0.7 auf der
SD-Karte einer HERO4 Silver mit modifizierter Firmware 5.00. Diese Version
bietet weiterhin Farbbalken mit einem wandernden weißen Feld an. Sie dient
nur zur Diagnose. Ein Bild der Umgebung ist in diesem Modus nicht vorgesehen.

Installation
1. Alle Kamera-Apps und Teams vollständig schließen. Kamera vom USB-Kabel
   trennen, normal ausschalten, Schreibende abwarten, Akku herausnehmen
   und die Karte am PC öffnen. h4.sh und den Ordner h4 auf dem PC sichern.
2. ZIP vollständig auf dem PC entpacken. Keine Firmwaredateien verwenden.
   Bei UPDATE mit Firmwaredaten, h4/install, h4/uninstall, h4/shell oder
   h4/ether_only auf der Karte diesen Versuch nicht starten. h4/debug
   bleibt aktiv. h4/res bleibt 8. Nur am eigenen PC testen.
3. Nur Test/h4/h4cam.ko in den vorhandenen Ordner h4 der SD-Karte kopieren
   und die bisherige Datei ersetzen. h4uvc aus v0.7 unbedingt beibehalten.
   Keine Ordner ersetzen und keine weiteren Dateien kopieren.
   Zum Prüfen im Ordner h4 im Explorer in der Adresszeile powershell
   eingeben. Die folgenden Befehle lesen nur die Prüfsummen.

   (Get-FileHash .\h4cam.ko -Algorithm SHA256).Hash
   (Get-FileHash .\h4uvc -Algorithm SHA256).Hash

   Erwartet für h4cam.ko siehe SHA256SUMS.txt unter Test.
   Erwartet für das unveränderte h4uvc aus dem MJPEG-Paket v0.7
   5fe876565981462f09596c44b403374da275a22e9d73c60d2c6ba4596492cc27
   Bei abweichenden Werten die Sicherung wiederherstellen.
4. Karte sicher auswerfen. Karte und Akku einsetzen. Kamera ohne USB starten,
   60 Sekunden warten und direkt per USB anschließen. 25 Sekunden warten.

Test
5. Es sollte kein aktives USB-Mikrofon dieser GoPro mehr erscheinen.
   Ein gespeicherter, nicht verbundener Windows-Geräteeintrag ist möglich.
   Nur die lokale Teams-Vorschau öffnen. GoPro und PC-Mikrofon wählen,
   Hintergrundeffekte ausschalten. 30 Sekunden beobachten. Ist die Kamera
   auswählbar? Erscheinen Farbbalken? Wandert das weiße Feld unten?
   Keine Besprechung starten. HERO4-Live.exe v0.5 ist nur für H.264.
6. Teams über das Symbol im Infobereich vollständig beenden. 15 Sekunden
   warten. Nur falls kein bewegter Marker erschien, die Windows-Kamera-App
   öffnen, zur GoPro wechseln und ebenfalls 30 Sekunden beobachten.
   Die Ergebnisse pro Anwendung und eventuelle Fehlercodes notieren.
7. App schließen. 15 Sekunden warten. USB abziehen und die Kamera noch
   15 Sekunden mit Akku laufen lassen, damit der Abschluss im Log landet.
   Normal ausschalten und nach Schreibende die Protokolle vor dem nächsten
   Start sichern. Benötigt werden h4/uvc/kernel.log und h4/uvc/h4uvc.log.
   h4_usb.log im Hauptverzeichnis kann beim Einordnen der Verbindung helfen.
   Keine Protokolle öffentlich ins Repository hochladen.

Rückbau
Nach dem Test oder bei Problemen USB trennen, Kamera normal ausschalten,
Schreibende abwarten, Akku herausnehmen und die Karte am PC öffnen.

• Zurück zu den Farbbalken mit Mikrofon (v0.7) geht es durch Wiederherstellen
  der gesicherten Datei h4cam.ko. Eine bytegleiche Kopie ist unter
  Rueckbau/h4/h4cam.ko enthalten. h4uvc bleibt auf v0.7.
• Für das echte H.264-Kamerabild beide früheren Dateien h4cam.ko v0.2 und
  h4uvc v0.6 wiederherstellen. Beide stehen in Rueckbau/h4 des früheren
  ZIP-Pakets v0.7. Keine Versionen mischen.
  https://github.com/sgmaethor-hub/hero4-webcam-silver/releases/tag/windows-mjpeg-test-v0.7

Karte sicher auswerfen und kalt starten. Ohne Karte lässt sich der reine
SD-Start umgehen. Kein erneutes Flashen erforderlich.
