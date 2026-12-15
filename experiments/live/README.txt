HERO4 Silver · Windows MJPEG Live v0.9 · experimenteller SD-Test

Nur für die bereits modifizierte Firmware 5.00 mit funktionierenden
Farbbalken in Teams und deaktiviertem GoPro-Mikrofon (v0.8).

Diese Version kann die echte Umgebung zeigen. Die GoPro auf einen
unverfänglichen Gegenstand richten und nur die lokale Vorschau verwenden.
Die Bewegung wird voraussichtlich ruckeln. Ein paar neue Bilder pro Sekunde
wären für diesen ersten Versuch ein Erfolg. Die Bildrate der Kamera unter
Last ist noch unbekannt. Das GoPro-Mikrofon bleibt aus.

Installation
1. Teams auch im Infobereich beenden. Alle Kamera-Apps schließen. USB
   abziehen, Kamera normal ausschalten, Schreibende abwarten, Akku
   herausnehmen. Karte am PC öffnen. h4.sh und den Ordner h4 sichern.
2. ZIP am PC vollständig entpacken. Keine Firmwaredateien verwenden.
   Bei UPDATE mit Firmwaredaten, h4/install, h4/uninstall, h4/shell
   oder h4/ether_only auf der Karte diesen Versuch nicht starten.
3. Nur die Datei Test/h4/h4uvc aus dem ZIP in den vorhandenen Ordner h4
   der SD-Karte kopieren und die alte Datei ersetzen. Keine Dateiendung
   hinzufügen. Keinen Ordner ersetzen. h4cam.ko aus v0.8, h4/res mit
   dem Wert 8, h4/debug und alle anderen Dateien unverändert lassen.
4. Optional im Ordner h4 auf der Karte in die Adresszeile des Explorers
   powershell eintippen und die beiden Prüfsummen abfragen.

   (Get-FileHash .\h4uvc -Algorithm SHA256).Hash
   (Get-FileHash .\h4cam.ko -Algorithm SHA256).Hash

   h4uvc muss dem Eintrag Test/h4/h4uvc in SHA256SUMS.txt entsprechen.
   Für h4cam.ko aus v0.8 gilt
   f64ed64a042657cfa03501d1e7c97170a98c8080af09145cb6f531ad60b2e3e7
   Bei abweichenden Werten die Sicherung wiederherstellen.

Test mit Akku
5. Karte sicher auswerfen. Karte und Akku einsetzen, ohne USB starten,
   60 Sekunden warten, direkt am PC anschließen, 25 Sekunden warten.
6. In Teams unter Einstellungen und Geräte die GoPro und ein separates
   Mikrofon wählen. Effekte ausschalten. In der Vorschau 30 Sekunden
   lang einen farbigen Gegenstand langsam ins Bild und wieder heraus
   bewegen. Keine Besprechung starten. Keine weitere Kamera-App öffnen.
   Bei starker Erwärmung oder Neustarts den Test sofort beenden.
7. Ergebnis notieren. Ist die Umgebung sichtbar? Folgt das Bild der
   Bewegung, bleibt es stehen oder ist es schwarz? Sind noch Balken zu
   sehen, ist wahrscheinlich noch das alte Programm im Arbeitsspeicher.
8. Teams vollständig schließen, 15 Sekunden warten, USB abziehen und
   mit Akku weitere 15 Sekunden warten. Normal ausschalten und nach
   Schreibende die Logs vor dem nächsten Start von der Karte sichern.

   h4/uvc/h4uvc.log
   h4/uvc/kernel.log
   h4_usb.log im Hauptverzeichnis, falls vorhanden

   Protokolle privat teilen. Ein Foto oder Video ist nicht nötig.

Rückbau
Nach dem Ausschalten und Schreibende Akku entfernen. Die gesicherte
Datei h4uvc oder die mitgelieferte Datei Rueckbau/h4/h4uvc zurück in den
Ordner h4 der Karte kopieren. h4cam.ko aus v0.8 bleibt auf der Karte.
Sicher auswerfen und kalt starten. Damit gelten wieder die Farbbalken
ohne USB-Mikrofon. Bei Startproblemen die Kamera ohne Karte starten.

Für die frühere H.264-Konfiguration beide Dateien h4uvc und h4cam.ko
aus Rueckbau/h4 des Pakets v0.7 verwenden. Kein Firmwareupdate nötig.
https://github.com/sgmaethor-hub/hero4-webcam-silver/releases/tag/windows-mjpeg-test-v0.7
