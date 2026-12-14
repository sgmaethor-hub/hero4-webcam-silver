HERO4 Windows Live v0.5 · Windows 11 x64
Lokaler Bildtest mit dem Windows-H.264-Decoder. Keine Installation oder
Änderung der SD-Karte, kein Ton, keine Aufnahme und keine virtuelle Kamera.

1. Teams, Kamera-App, OBS und andere Kameraanwendungen vollständig beenden.
   h4cam.ko v0.2 und h4uvc v0.3 auf der SD-Karte behalten.
2. GoPro ohne Kabel einschalten, 60 Sekunden warten und per USB verbinden.
   Weitere 25 Sekunden warten. Nur ein Gerät mit der Kennung 1D6B:0104 MI_02
   anschließen. Diese Kennung ist nicht exklusiv für die GoPro.
3. Das ZIP auf dem PC vollständig in einen eigenen Ordner entpacken.
   HERO4-Live.exe als normaler Benutzer öffnen. Die EXE ist unsigniert.
   Bei einer Sperre die Schutzfunktionen von Windows eingeschaltet lassen.
4. 1080p starten. Das Fenster sollte ein bewegtes Bild zeigen. Keine Aufnahme.
   Für mindestens 30 Sekunden beobachten. Mit Esc oder dem Fensterkreuz
   beenden. Erst nach dem Schließen des Fensters die Kamera abziehen.
5. Für 720p die EXE erneut öffnen und diesmal 720p starten. Bei ausbleibendem
   Bild nach 30 Sekunden schließen und den Bericht aufbewahren. Bei einem
   blockierten Treiber beendet sich die Anwendung nach dem Schließen nach
   etwa fünf Sekunden selbst.
6. Neben der EXE entsteht pro Start eine Datei HERO4-Live-...txt mit dem
   gewählten Modus, Windows-Fehlercodes und Bildzählern. Keine Speicherung
   von Audio- oder Videodaten, keine Netzwerkübertragung. decoder-test.txt
   ist der automatische Test mit synthetischen Testbildern aus dem Build.
   Zum Entfernen den entpackten Testordner löschen.

Der Test nutzt Media Foundation und den Windows-Decoder. Er macht die
GoPro nicht automatisch in der Kamera-App oder Teams auswählbar.
Lizenz GPL-2.0, siehe LICENSE. Quellcode unter src. Zum Nachbau in der
x64 Native Tools Command Prompt von Visual Studio 2022 mit Windows SDK
src/windows-view/build.cmd ausführen. Die beiden MP4-Dateien sind synthetische
rot-blaue Testfelder mit je 12 Bildern. Sie werden nur im Selbsttest gelesen.

Optionaler Versuch für Microsoft Teams mit OBS Studio
-----------------------------------------------------
Die direkte Verwendung der HERO4 in Teams ist weiterhin ungeklärt.
Falls du OBS ausprobieren möchtest, nutze https://obsproject.com/de/download
und schließe die HERO4-Vorschau sowie andere Kameraanwendungen vorher.

In OBS unter Quellen auf + klicken und Videoaufnahmegerät hinzufügen.
GoPro HERO4 wählen und Auflösung/FPS-Typ auf Benutzerdefiniert stellen.
Mit 1920 × 1080, 29,97 Bildern/s und Videoformat H264 beginnen, sofern
angeboten. Bei Bedarf 1280 × 720 testen. Sobald ein Bild zu sehen ist,
nur die gewünschte Szene zeigen und in OBS „Virtuelle Kamera starten“.
In Teams unter Einstellungen > Geräte die „OBS Virtual Camera“ und ein
separates Mikrofon auswählen. Eine Übertragung oder Aufnahme in OBS
ist hierfür nicht erforderlich.

Falls der direkte Zugriff in OBS scheitert, die Videoquelle entfernen.
Wenn HERO4-Live ein bewegtes Bild liefert, kann OBS stattdessen per
Fensteraufnahme nur dieses Vorschaufenster erfassen. Vor dem Anruf den
Bildausschnitt prüfen. Zum Beenden die virtuelle Kamera in OBS stoppen.
