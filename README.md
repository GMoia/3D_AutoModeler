# 3D AutoModeler

Applicazione desktop (Qt/C++) che ricostruisce automaticamente un **solido 3D** a partire da **tre proiezioni ortografiche 2D** (frontale, laterale, dall'alto) disegnate dall'utente.

Sviluppata come progetto di stage e tesi triennale in Informatica (Università degli Studi di Milano-Bicocca, 2026): *«Ricostruzione automatica di solidi 3D da proiezioni ortografiche 2D»*.

<!-- TODO: aggiungi la figura teaser (viste di input + solido ricostruito) in docs/images/teaser.png -->
![Dalle tre viste al solido ricostruito](docs/images/teaser.png)

## Come funziona

Una singola vista ortografica è compatibile con infiniti solidi diversi; l'intersezione delle informazioni delle tre viste, invece, determina un solido coerente con tutte le proiezioni. L'applicazione usa il paradigma della **Constructive Solid Geometry (CSG)**: ogni vista viene estrusa, e i solidi risultanti vengono combinati con operazioni booleane.

1. **Disegno**: l'utente traccia i profili su tre canvas, con segmenti rettilinei o a mano libera.
2. **Identificazione dei poligoni**: algoritmo su struttura dati half-edge che trova le regioni chiuse, anche con vertici di diramazione multipli e "ponti" (dettagli collegati da un solo segmento). Complessità O(V+E).
3. **Triangolazione** dei poligoni (libreria Triangle, tramite libigl).
4. **Estrusione** in prismi chiusi lungo l'asse della vista di provenienza.
5. **Operazioni booleane** a precisione aritmetica esatta (CGAL): unione dei solidi di ciascuna vista, poi intersezione a tre vie.
6. **Rendering** in OpenGL (flat shading, telecamera adattata al modello) ed **export OBJ**.

## Funzionalità

- Tre canvas di disegno più una vista 3D OpenGL nella stessa finestra.
- Disegno rettilineo e a mano libera (il tratto curvo viene semplificato con Douglas-Peucker).
- Snap alle linee, spezzatura automatica dei segmenti agli incroci, linee guida generate sugli altri piani.
- Immagine di sfondo caricabile su ogni canvas per il ricalco.
- Pan e zoom dei canvas, modalità schermo intero per la vista 3D.
- Editing di base: spostamento e cancellazione di segmenti, pulizia del canvas.
- La pipeline funziona anche con meno di tre viste disegnate.

## Struttura del codice

| Modulo | Ruolo |
|---|---|
| `FaceCanvas2D` | widget di disegno (input, snap, intersezioni, immagini di sfondo) |
| `PolygonBuilder` | identificazione dei poligoni chiusi (half-edge) |
| `Extruder` | triangolazione ed estrusione, mappatura delle viste sugli assi 3D |
| `MeshBoolean` | unione per vista e intersezione a tre vie (CGAL `mesh_boolean`) |
| `MeshIO` | export OBJ |

## Requisiti

Sviluppata e testata su **Windows**.

| Dipendenza | Note |
|---|---|
| [Qt](https://doc.qt.io/) 6.11 | kit MinGW 64-bit, build con **qmake** |
| [libigl](https://libigl.github.io/) | header-only (moduli `igl::triangle` e `igl::copyleft::cgal`) |
| [CGAL](https://www.cgal.org/) | operazioni booleane a precisione esatta |
| [GMP](https://gmplib.org/) e [MPFR](https://www.mpfr.org/) | librerie precompilate, richieste da CGAL |
| [Boost](https://www.boost.org/) | header-only, richiesta da CGAL |
| [Eigen](https://libeigen.gitlab.io/) | matrici per vertici e facce |
| [Triangle](https://www.cs.cmu.edu/~quake/triangle.html) | compilata come modulo C++ |

> Le librerie **non sono incluse** in questo repository.

## Compilazione (Windows)

1. Installa Qt 6.11 con il kit **MinGW 64-bit** e apri il progetto in Qt Creator.
2. Prepara GMP e MPFR **con l'ambiente `mingw64` di MSYS2** (esempio: `pacman -S mingw-w64-x86_64-gmp mingw-w64-x86_64-mpfr`). La runtime C deve coincidere con quella del toolchain MinGW di Qt: un mix tra runtime diverse (`msvcrt` / `ucrt`) causa heap corruption e crash.
3. Scarica Eigen, libigl, CGAL e Boost.
4. Ottieni il sorgente di Triangle ed estendilo come modulo C++ (file `.cpp`).
5. Apri il file `.pro` e imposta i percorsi delle dipendenze sul tuo sistema.
   <!-- TODO: elenca le variabili/percorsi del .pro da modificare, o spostali in un file locale ignorato da git -->
6. Verifica i flag di compilazione (aggiungili a `QMAKE_CXXFLAGS` se mancano):
   - `-Wa,-mbig-obj` e `-O1`, per i limiti del formato oggetto COFF con CGAL;
   - `-Wno-narrowing`, per compilare Triangle come C++11 o successivo.
7. Compila (circa 3 minuti; l'eseguibile pesa circa 70 MB).

Per Triangle serve anche sostituire `unsigned long` con `INT_PTR` nei punti in cui la dimensione del tipo cambia tra sistemi operativi.

## Uso

- **Tasto sinistro**: avvia e conclude un segmento. **Tasto destro** durante il tracciamento: annulla il segmento in corso. **Tasto centrale**: sposta la vista del canvas.
- Barra degli strumenti, da sinistra a destra: reset di zoom e posizione, zoom in, zoom out, modalità interazione, modalità disegno rettilineo, modalità disegno curvo, esecuzione della pipeline e salvataggio del solido, schermo intero, caricamento dell'immagine di sfondo, cancellazione delle immagini di sfondo, cancellazione dei segmenti disegnati.

<!-- TODO: aggiungi uno screenshot dell'interfaccia in docs/images/interfaccia.png -->
![Interfaccia](docs/images/interfaccia.png)

## Validazione

Ogni componente della pipeline è stato verificato con criteri indipendenti: conservazione dell'area (formula di Shoelace), formula di Eulero per i grafi planari, prodotto vettoriale per l'orientamento delle normali, confronto con Blender. È stato inoltre eseguito un test end-to-end su un profilo auto-intersecante disegnato a mano libera. I dettagli sono nella tesi.

## Limiti noti

- **Intersezione segmento-segmento**: la funzione di Qt `QLineF::intersects()` usata inizialmente non ha tolleranza e può mancare incroci quasi paralleli. È stata mitigata con una funzione alternativa con margine, ma non si può escludere del tutto in casi sfavorevoli.
- **Booleane sequenziali**: con molte combinazioni o geometria molto segmentata `mesh_boolean` può fallire occasionalmente (comportamento coerente con la segnalazione [libigl#1806](https://github.com/libigl/libigl/issues/1806)).
- **Schermo intero**: breve lampeggiamento a schermo nero nella transizione finestra / schermo intero.
- **Export OBJ**: produce sempre quattro file con nomi predefiniti, senza possibilità di scelta.
- **Undo/redo** non implementato.

## Sviluppi futuri

Vedi anche la sezione *Issues*.

- Autotracciamento del disegno dall'immagine di sfondo (rilevamento dei contorni e semplificazione).
- Marcatura di poligoni come fori, per modellare cavità interne.
- Export STL e glTF; materiali e colori.
- Cronologia di undo/redo e spostamento dei segmenti con snap.
- Feedback visivo sulla chiusura dei poligoni durante il disegno.
- Pre-elaborazione del disegno in aritmetica esatta; combinazione delle booleane a coppie (albero binario) al posto di quella sequenziale.

## Tesi

La tesi completa, con architettura, algoritmi e risultati sperimentali, è disponibile in [docs/](docs/).
<!-- TODO: aggiungi il PDF della tesi (valuta di togliere la copertina, che riporta la matricola) e linkalo qui -->

## Licenza

<!-- TODO: scegli una licenza e aggiungi il file LICENSE. Il progetto usa componenti con licenza GPL (moduli copyleft di libigl, CGAL): scegli di conseguenza e verifica le licenze di tutte le dipendenze, Triangle inclusa (ha una licenza propria con restrizioni). -->
Vedi il file `LICENSE`.

## Autore

Gabriele Moia, Università degli Studi di Milano-Bicocca.
