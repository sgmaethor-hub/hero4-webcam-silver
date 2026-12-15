HERO4 Windows MJPEG-Test v0.7 · nur für die bereits modifizierte HERO4 Silver 5.00

Ziel und erwartetes Bild
Prüfen, ob Teams die GoPro als MJPEG-Webcam öffnen kann. Erwartet werden
Farbbalken mit einem weißen Feld, das unten etwa alle 0,5 Sekunden
weiterspringt. Dieser Test zeigt ausschließlich das künstliche Prüfbild.
Das Mikrofon kann weiterhin echten Ton liefern. Nur in der lokalen Vorschau
testen, ohne Anruf. Die bisherige Kameravorschau HERO4-Live.exe v0.5
verarbeitet nur H.264. Für diesen Test bleibt sie geschlossen.

Vorbereitung
1. Alle Kamera-Apps und Teams vollständig beenden. USB trennen, Kamera normal
   ausschalten, Schreibende abwarten, Akku herausnehmen und Karte am PC öffnen.
2. h4.sh und den Ordner h4 der Karte auf den PC sichern. Sicherung kontrollieren.
   Vorausgesetzt sind h4cam.ko v0.2 und h4uvc v0.6. Erwartete Prüfsummen
   stehen in SHA256SUMS.txt unter Rueckbau. Bei anderen Versionen abbrechen.
3. Das ZIP auf dem PC vollständig entpacken. Keine Firmwaredateien verwenden.
   Kein Flashen. Bei UPDATE mit Firmwaredaten, h4/install, h4/uninstall,
   h4/shell oder h4/ether_only auf der Karte die Kamera damit nicht starten.
   h4/debug aktiviert lassen, h4/res bleibt 8.

Installation
4. Aus dem entpackten Ordner Test/h4 nur die zwei Dateien h4cam.ko und h4uvc
   in den bestehenden Ordner h4 auf der Karte kopieren und beide ersetzen.
   Nie die Versionen mischen. h4uvc hat keine Endung. Keine Ordner ersetzen.
   Die Dateien im Explorer mit sichtbaren Endungen prüfen. Optional im Ordner
   h4 in die Adresszeile powershell eingeben und beide Prüfsummen vergleichen.

   (Get-FileHash .\h4cam.ko -Algorithm SHA256).Hash
   (Get-FileHash .\h4uvc -Algorithm SHA256).Hash

   Erwartete Werte siehe SHA256SUMS.txt unter Test. Alle weiteren Dateien
   und insbesondere h4.sh bleiben unverändert. Bei einem Kopierfehler beide
   Originale vor dem Start wiederherstellen.

Test
5. Karte sicher auswerfen. Karte und Akku einsetzen. Kamera ohne Kabel starten,
   60 Sekunden warten und direkt per USB mit dem eigenen PC verbinden.
   Weitere 25 Sekunden warten. Nur Teams öffnen. Unter Einstellungen > Geräte
   die GoPro und ein separates Mikrofon wählen, Kameraeffekte ausschalten.
   30 Sekunden beobachten. Ist die GoPro auswählbar? Sind die Farbbalken zu
   sehen? Bewegt sich das weiße Feld? Fehlermeldungen notieren.
6. Teams vollständig beenden. 15 Sekunden warten. Nur wenn Teams kein Bild
   liefert, anschließend die Windows-Kamera-App testen und Ergebnis getrennt
   notieren. Bei einer Fehlermeldung im Geräte-Manager den Code notieren.
   Bei Problemen keine Treiber umstellen und keine Schutzfunktionen abschalten.
7. App schließen, 15 Sekunden warten, USB trennen und normal ausschalten.
   Nach Schreibende Akku und Karte entnehmen. Vor dem nächsten Kamerastart
   h4/uvc/h4uvc.log und h4/uvc/kernel.log sichern. Protokolle nicht öffentlich
   hochladen. Reihenfolge der Tests und Ergebnis pro App mit angeben.

Rückbau auf das echte H.264-Livebild
8. Auf der ausgeschalteten Kamera mit entnommener Karte beide gesicherten
   Originaldateien h4cam.ko und h4uvc im Ordner h4 wiederherstellen. Alternativ
   das geprüfte Paar aus Rueckbau/h4 verwenden. Prüfsummen kontrollieren.
   Karte sicher auswerfen. Ohne USB neu starten. Die bisherige HERO4-Live.exe
   v0.5 ist dann wieder für das Kamerabild nutzbar. Ohne Karte lässt sich der
   reine SD-Start umgehen.
