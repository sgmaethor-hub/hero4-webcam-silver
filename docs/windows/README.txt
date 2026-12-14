HERO4-Windows-Webcam-Experimental-v0.2
SD-Kartentest für die HERO4 Silver mit bereits modifizierter Firmware 5.00
und dem bereits funktionierenden Startskript aus hero4-webcam v1.3.0

Ziel
Der Test prüft, ob Windows 11 nach Korrektur des UVC-Deskriptors das
Videogerät starten kann. Ein Bild, die Tonübertragung und das Verschwinden
von Code 10 sind bislang nicht an der Kamera bestätigt.

Wichtig
Nur die Datei h4\h4cam.ko wird ausgetauscht. Nichts flashen, keine
Treiber installieren, keine Werkseinstellungen laden. Das Paket ist kein
vollständiges SD-Karten-Abbild. Benutze einen vertrauten PC und ein
USB-Datenkabel. Ein fehlerhaftes Kernelmodul kann die Kamera aufhängen.

Vorbereiten
1. ZIP auf dem PC vollständig entpacken. In Windows unter Ansicht > Einblenden
   die Dateinamenerweiterungen anzeigen lassen.
2. USB abziehen, Kamera normal ausschalten, Ende der Schreibaktivität abwarten.
   Akku herausnehmen und die SD-Karte mit dem Kartenleser öffnen.
3. h4.sh und den gesamten Ordner h4 der Karte in einen neuen Sicherungsordner
   auf dem PC kopieren. Prüfen, dass dort h4\h4cam.ko vorhanden ist.
   Auch vorhandene Protokolle sichern. Beim nächsten Start können sie rotieren.
4. Bei einem UPDATE-Ordner mit Firmwaredaten oder bei h4\install, h4\uninstall,
   h4\shell oder h4\ether_only den Test abbrechen. Dieses Paket ist für
   den reinen SD-Betrieb ohne interne Installation und ohne Root-Shell.
   h4\res mit 8 und die Datei h4\debug unverändert lassen.

Prüfsumme ohne Programmierkenntnisse
Im Explorer den jeweiligen Ordner h4 öffnen. In seine Adressleiste
powershell eingeben und die Eingabetaste drücken. Diesen Befehl einfügen

    (Get-FileHash .\h4cam.ko -Algorithm SHA256).Hash

Vergleichen. Groß- und Kleinschreibung ist egal.
Original v1.3.0 auf der Karte und in der Sicherung
9d9e3cb93997d06c047fdd20449726b3159d31cbdbe498c37f30ffe848db763c
Testdatei aus dem entpackten ZIP und nach dem Kopieren auf die Karte
3e3aad79c485823cb375795da766dc2be3686388545d68e4b6d26faaeba1aa66
Bei Abweichung nicht starten. Gegebenenfalls die Sicherung zurückkopieren.

Einbauen und testen
1. Nur die entpackte h4\h4cam.ko in den vorhandenen Ordner h4 auf der
   Karte kopieren und die Datei ersetzen. Kein zweites h4 anlegen.
   Die Prüfsumme der Karte nochmals kontrollieren. Karte sicher auswerfen.
2. Karte und Akku einsetzen. Kamera ohne USB einschalten und etwa 60 Sekunden
   warten. Dann direkt am gleichen USB-Port des Windows-PCs anschließen.
   Ein kurzes Trennen und Wiederverbinden beim Start ist möglich.
3. Im Geräte-Manager unter Kameras den GoPro-Eintrag öffnen. Gerätestatus und
   Fehlercode für MI_02 festhalten. Der Produkttext HERO4 Black bleibt stehen.
   Ein unbekanntes CDC-ECM-Gerät ist separat zu bewerten.
4. USB Device Tree Viewer aktualisieren. Bericht speichern. Erwartet werden
   bLength 0x0C, bmVideoStandards 0, VideoControl 0x0034, VideoStreaming
   0x006C und bei sechs Interfaces Gesamtlänge 0x017C. Bei 0x0B wurde der
   neue Deskriptor nicht beobachtet. Dann zuerst Startprotokoll und Hash prüfen.
5. Falls MI_02 startet, in der Windows-Kamera-App die GoPro auswählen.
   Bild mindestens 30 Sekunden beobachten, App schließen und erneut öffnen.
   Falls verfügbar beide Auflösungen testen. Mikrofon separat in Windows
   unter System > Sound > Eingabe testen. Ein gestarteter Treiber beweist
   keine Tonübertragung.
6. Bei Fehlern vor einem weiteren Start sichern, soweit vorhanden
   h4.log, h4_usb.log, h4\uvc\h4uvc.log und h4\uvc\kernel.log sowie
   die zugehörigen .prev.log-Dateien, USB-Bericht und Gerätestatus.
   Vor öffentlicher Weitergabe persönliche Daten und Seriennummern entfernen.

Rückkehr zur Version v1.3.0
USB trennen. Kamera ausschalten, Schreibende abwarten, Akku und Karte
herausnehmen. Bei einem Hänger zuerst das normale Ausschalten versuchen.
Nur wenn die Kamera nicht reagiert, Strom trennen. Dabei kann die letzte
Datei verloren gehen. Mit dem Kartenleser die gesicherte Originaldatei
h4\h4cam.ko zurückkopieren und den Original-Hash prüfen. Karte sicher
auswerfen, einsetzen und kalt starten. Falls nötig das Original aus
hero4-webcam-v1.3.0.zip holen und ebenfalls nur diese Datei zurückkopieren.
https://github.com/victor-torres/hero4-webcam/releases/tag/v1.3.0

Bei reinem SD-Betrieb kann die Kamera zur Diagnose auch ohne diese Karte
starten. Die bereits modifizierte Firmware bleibt in jedem Fall erhalten.
