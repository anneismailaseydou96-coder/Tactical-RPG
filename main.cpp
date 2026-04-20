// ============================================================================
// MAIN.CPP — Point d'entree du jeu
// ============================================================================
// Tout est orchestre par GameApp. main() ne fait que creer, lancer, fermer.
// ============================================================================

#include "GameApp.h"

int main() {
    GameApp app;   // Cree le controleur du jeu
    app.init();    // Ouvre la fenetre, place les agents
    app.run();     // Boucle principale (tourne jusqu'a fermeture)
    app.close();   // Libere les ressources
    return 0;
}
