# TPDonjonProc

Projet Unreal Engine 5.4 illustrant un générateur de donjon procédural basé sur Wave Function Collapse (WFC). Le template third person sert de base jouable tandis qu’un ensemble de tuiles C++/Blueprints instancie la géométrie du donjon à l’exécution.

## Pré-requis
- Unreal Engine 5.4 (chemin par défaut `D:\Epic Games\UE_5.4` utilisé lors du développement).
- Outils Visual Studio/Build Tools pour compiler le module C++.
- Un catalogage de pièces (`DA_TileSet_Main`) déjà renseigné dans l’éditeur (Start, Boss, Corridors, etc.).

## Structure
- `Source/TPDonjonProc/WFCTileSet.*` – Types de données exposés (sockets, définitions de tuile, primary asset).
- `Source/TPDonjonProc/WFCSolver/` – Solver WFC découpé en modules (`Core`, `Generation`, `Propagation`, `Utility`).
- `Source/TPDonjonProc/WFCBlueprintLibrary.*` – Wrapper Blueprint pour lancer la génération côté gameplay.
- `Source/TPDonjonProc/WFCDungeonGenerator.*` – Acteur responsable du run du solver, du spawn des tuiles et du debug visuel.
- `Content/Donjon/Tiles/` – Blueprints des salles (murs à ±300 uu pour les cellules de 600 uu).
- `Content/DA_TileSet_Main` – Data Asset décrivant l’ensemble des tuiles disponibles et leurs sockets.

## Utilisation
1. Ouvrir `TPDonjonProc.uproject` avec UE 5.4, générer les fichiers projet si demandé.
2. Compiler (`Ctrl+Shift+B`) ou `Build.bat` pour intégrer les nouveaux modules WFC.
3. Vérifier que `DA_TileSet_Main` référence toutes les pièces et que les sockets North/East/South/West utilisent `Door` / `Wall` (bool `bIsDoor`).
4. Placer l’acteur `BP_WFCDungeonGenerator` dans la carte :
   - assigne `TileSet = DA_TileSet_Main`,
   - configure `GridWidth/Height`, `CellSize` (600 par défaut), `MaxAttempts`, `Seed`,
   - active `bAutoGenerateOnBeginPlay` pour générer au lancement ou expose une commande Blueprint personnalisée.
5. Lancer la scène : Start et Boss se placent sur le périmètre, la grille est remplie par WFC et reste toujours connectée (contrôle BFS). Utilise `bDrawDebugBoxes` pour visualiser la grille, et la touche/regénération projetée pour tester plusieurs seeds.

## Personnalisation
- **Nouvelles tuiles** : ajoute un Blueprint dans `Content/Donjon/Tiles`, configure les murs (Nord = +Y, Est = +X) puis renseigne `DA_TileSet_Main`.
- **Rotation** : coche `bAllowRotation` pour autoriser la tuile à pivoter de 90° ; Start/Boss l’utilisent pour s’orienter vers l’intérieur tout en restant sur le bord.
- **Debug** : `WFCSolver` ne logue que les échecs (contrainte impossible, seed sans chemin, etc.) afin de rester lisible. Active `bDrawDebugBoxes` pour déboguer l’orientation directement dans le niveau.
