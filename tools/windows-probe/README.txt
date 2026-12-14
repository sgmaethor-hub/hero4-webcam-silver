HERO4 Windows-Diagnose v0.4 | Windows 11 x64 | Test auf dem PC
Voraussetzung ist die bestehende SD-Installation mit h4cam.ko v0.2 und h4uvc v0.3.
Die SD-Karte bleibt unverändert. Kein Flashen, kein Treiber und keine Installation.

1. Teams, Kamera-App, Browser mit Kamerazugriff und OBS vollständig schließen.
2. GoPro ohne USB einschalten. 60 Sekunden warten und direkt anschließen.
   Nach dem Anschließen weitere 25 Sekunden warten. Kein zweites Gerät mit
   der gleichen USB-Kennung anschließen. Kamera auf eine neutrale Fläche richten.
3. Das ZIP auf dem PC über "Alle extrahieren" in einen eigenen Ordner entpacken.
   Nur HERO4-Test.exe aus diesem Ordner als normaler Benutzer öffnen. Die EXE
   ist nicht signiert. Bei einer Sperre keine Windows-Schutzfunktion abschalten.
4. Zum Start die Eingabetaste drücken. Während des Tests keine andere Kamera-App
   öffnen und USB angeschlossen lassen. Warte auf "Fertig" oder einen Timeout.
5. Die Datei HERO4-Test-...txt neben der EXE sichern. Noch 15 Sekunden warten,
   USB trennen, Kamera normal ausschalten, dann h4/uvc/h4uvc.log und
   h4/uvc/kernel.log sichern. Die drei Berichte zusammen auswerten.

Das Programm öffnet nur ein eindeutig passendes Videogerät mit VID 1D6B,
PID 0104 und MI_02. Diese Kennung wird auch von anderen USB-Gadgets genutzt.
Es fordert H.264 über DirectShow bei 1080p und 720p an und fragt anschließend
Media Foundation nach nativen Formaten. Wenn verfügbar, wird ein nativer
H.264-Modus auch dort gelesen. Jeder Test hat eine Zeitgrenze von 35 Sekunden.
Ein Timeout beendet das Programm. Ein Teilbericht bleibt erhalten.

Das Programm erstellt kein Bildfenster, speichert keine Videodaten, öffnet
kein Mikrofon und sendet nichts ins Netz. Es protokolliert nur Messwerte,
Formate und Windows-Rückgabecodes. 1 bedeutet, dass Nutzdaten angekommen sind.
0 allein sagt nicht, welcher Schritt scheiterte. SPS, PPS und IDR zählen
erkannte Annex-B-Muster. Fehlende Muster beweisen keinen Defekt.
Zum Entfernen genügt das Löschen des entpackten Testordners auf dem PC.

Quellcode GPL-2.0, siehe LICENSE. Build über die x64 Native Tools Command
Prompt von Visual Studio 2022 mit Windows SDK durch Aufruf von src/build.cmd.
