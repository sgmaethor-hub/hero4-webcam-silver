HERO4 Silver · Vergleich v0.9a · interne Videobitrate

Dieser freiwillige Test setzt ein sichtbares Kamerabild in Teams mit
h4uvc v0.9 und h4cam.ko v0.8 voraus. Wer mit dem Bild zufrieden ist,
kann v0.9 unverändert weiterverwenden. Keine neue Firmware, kein neuer
Treiber, kein neues Kameraprogramm. Das GoPro-Mikrofon bleibt aus.

Ziel
Die GoPro braucht für die Umwandlung von H.264 in MJPEG viel Rechenzeit.
Wir senken die Zielbitrate der internen H.264-Vorschau von 8 auf 2,4 Mbit/s.
So müssen weniger Daten durch die Kamera laufen. Eine schnellere Bewegung
ist möglich, ebenso weniger Bilddetails. Auflösung, USB-Format und die
Zahl der angebotenen Bilder pro Sekunde bleiben gleich.

Installation
1. Alle Kamera-Apps und Teams schließen. USB trennen, Kamera normal
   ausschalten, Schreibende abwarten, Akku herausnehmen und die SD-Karte
   am PC öffnen. Ordner h4 sichern. Merken, ob es darin schon eine Datei
   bitrate gibt. Falls ja, die bisherige Datei separat am PC sichern.
2. ZIP vollständig am PC entpacken. Nur Test/h4/bitrate in den vorhandenen
   Ordner h4 auf der Karte kopieren. Die Datei heißt bitrate ohne .txt.
   Keinen Ordner ersetzen. h4uvc, h4cam.ko, h4.sh, h4/res mit Wert 8 und
   h4/debug unverändert lassen. Keine UPDATE-Dateien oder zusätzlichen
   Schalter wie install, uninstall, shell oder ether_only verwenden.
3. Karte sicher auswerfen. Karte und Akku einsetzen. Ohne USB einschalten,
   60 Sekunden warten und direkt am selben PC anschließen. Nach weiteren
   25 Sekunden nur die lokale Teams-Vorschau öffnen. GoPro und separates
   Mikrofon auswählen. Möglichst dieselbe Beleuchtung und Perspektive
   wie beim letzten Test verwenden. Hintergrundeffekte ausschalten.
4. Eine Minute lang beobachten. Einen Gegenstand langsam hin- und herbewegen.
   Bewegt er sich flüssiger? Bleibt er erkennbar oder wird er unscharf?
   Bei starker Erwärmung, Hängern oder Neustarts den Test beenden.
5. Teams vollständig schließen, 15 Sekunden warten, USB abziehen und die
   Kamera noch 15 Sekunden mit Akku laufen lassen. Normal ausschalten.
   Nach Schreibende vor dem nächsten Start die drei Dateien sichern und
   privat teilen. Ein Bild der Umgebung ist nicht nötig.

   h4/uvc/h4uvc.log
   h4/uvc/kernel.log
   h4_usb.log im Hauptverzeichnis, falls vorhanden

Rückbau
Bei ausgeschalteter Kamera nach Schreibende Akku entfernen. Gab es zuvor
keine Datei h4/bitrate, nur die neu hinzugefügte Datei entfernen. Andernfalls
die gesicherte Originaldatei wiederherstellen. Rueckbau/h4/bitrate setzt bei
Bedarf ausdrücklich den Standardwert 8000000. Karte sicher auswerfen,
Akku einsetzen und kalt starten. Ein Start ohne SD-Karte umgeht das
SD-Programm. Die v0.9-Programmdatei bleibt bei diesem Test erhalten.
