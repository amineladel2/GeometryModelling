# Visualiseur de maillages 3D

**Amine LADEL** — TP de modélisation géométrique (ESIEE Paris)

Application OpenGL de lecture, manipulation et traitement de maillages polygonaux, basée sur une structure half-edge.

---

## Bilan des devoirs obligatoires

Chaque exercice demandé est implémenté et accessible depuis l'application (menu contextuel ou au lancement).

### Lecture de maillage — `readFile`

- **Méthode :** `Mesh::readFile()`
- **Fichiers :** `src/mesh.cpp`, `include/mesh.h`
- **Objectif atteint :** import de fichiers `.obj` ; construction des sommets, faces et demi-arêtes ; liaison des pointeurs `next`, `prev` et `twin` pour former une structure half-edge valide.

### Calcul des normales — `computeNormals`

- **Méthode :** `Mesh::computeNormals()`, `Face::computeNormal()`, `Vertex::computeNormal()`
- **Fichiers :** `src/mesh.cpp`, `src/face.cpp`, `src/vertex.cpp`
- **Objectif atteint :** normale unitaire par face (produit vectoriel de deux arêtes) et par sommet (moyenne des normales des faces incidentes) ; utilisées pour l'éclairage et la détection de silhouette.

### Silhouette

- **Méthode :** détection dans `display()` (`src/main.cpp`)
- **Objectif atteint :** repérage des arêtes dont les deux faces adjacentes sont orientées différemment par rapport à la direction de vue ; affichage en rouge (menu **Draw → Silhouette**).

### Triangulation

- **Méthode :** `Mesh::triangulate()`, `Mesh::triangulate(Face*)`
- **Fichiers :** `src/mesh.cpp`
- **Objectif atteint :**
  - *Basique* — faces convexes : ear-clipping sur les polygones à n côtés ;
  - *Avancé* — faces concaves : même algorithme avec test barycentrique pour exclure les sommets situés dans l'oreille candidate ;
  - *Expert (non obligatoire)* — polygones avec trous : non implémenté.

### Tests de la structure half-edge

- **Méthode :** `testHalfEdges()`, `runAllTests()`
- **Fichiers :** `src/geometrytests.cpp`
- **Objectif atteint :** contrôle automatique au démarrage de la cohérence des pointeurs `twin`, `next`, `prev` et `source` ; tests complémentaires sur la triangulation et les normales.

### Surface de révolution

- **Méthode :** `Mesh::buildRevolutionSurface()`
- **Fichiers :** `src/mesh.cpp`, `src/main.cpp`
- **Objectif atteint :** génération d'un maillage quadrilatère par rotation d'un profil 2D autour de l'axe Y (menu **Revolution Surface**).

### Simplification par collapse

- **Méthode :** `Mesh::simplify()`
- **Fichiers :** `src/mesh.cpp`
- **Objectif atteint :** réduction itérative du maillage par collapse de l'arête la plus courte, jusqu'à environ 50 % du nombre initial de sommets (menu **Mesh Operations → Simplify**).

### Subdivision Catmull-Clark

- **Méthode :** `Mesh::subdivisionCatmullClark()`
- **Fichiers :** `src/mesh.cpp`
- **Objectif atteint :** une itération de subdivision avec calcul des points de face, d'arête et de sommet ; prise en charge des arêtes de bord (menu **Mesh Operations → Catmull-Clark**).

---

## Arborescence

```
TP/
├── CMakeLists.txt
├── tp1_geometry_modelling.pdf
├── include/          # en-têtes (mesh, halfedge, viewer…)
├── src/              # sources C++
├── assets/meshes/    # fichiers .obj
├── shaders/          # shaders GLSL
├── screenshots/      # captures de rendu
└── build/            # dossier de compilation (local, non versionné)
```

## Compilation

**Prérequis (macOS) :** CMake, OpenGL, GLEW, GLUT, GLM.

```bash
cd TP
rm -rf build && mkdir build && cd build
cmake ..
make
./TP
```

À la compilation, les shaders et le maillage `cgear.obj` sont copiés dans `build/`.

## Commandes utiles

| Action | Comment |
|---|---|
| Ouvrir le menu | Clic droit |
| Rotation | Clic gauche + glisser |
| Zoom | Touches fléchées |
| Maillage / wireframe / normales / silhouette | Menu **Draw** |
| Triangulation, surface de révolution | Entrées dédiées du menu |
| Catmull-Clark, simplification, inflate | Menu **Mesh Operations** |

## Maillages disponibles (`assets/meshes/`)

| Fichier | Usage |
|---|---|
| `cgear.obj` | maillage chargé par défaut |
| `cube.obj`, `apple.obj`, `dolphin.obj`, `hand.obj` | maillages de test supplémentaires |

## Captures d'écran (`screenshots/`)

Illustrations des résultats obtenus pour plusieurs devoirs :

- `readfile.png` — chargement du maillage
- `normals.png` — visualisation des normales
- `silhouette_1.png`, `silhouette_2.png` — silhouette (deux points de vue)
- `simplification_kelvin.png` — simplification
- `catmull_clark_kelvin_it1.png` … `it3.png` — trois itérations Catmull-Clark

---

## Utilisation de l'IA

J'ai utilisé ponctuellement une IA générative (environ **25 à 30 %** du travail global) pour :

- la **mise en page** et la **présentation** du code ;
- la **rédaction** de ce README ;
- certaines **fonctions complexes** (Catmull-Clark, triangulation concave, simplification par collapse), que j'ai adaptées, testées et comprises avant intégration ;
- le **diagnostic** de bugs ponctuels (compilation, pointeurs half-edge).

Le reste du projet (structure half-edge, lecture OBJ, normales, silhouette, surface de révolution, tests et viewer OpenGL) a été réalisé par moi, avec le support du cours.
