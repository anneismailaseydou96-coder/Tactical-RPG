// ============================================================================
// BASE.H — Bases typées avec capture temporisée
// ============================================================================
#ifndef BASE_H
#define BASE_H

enum class TypeBase {
    FORCE,    // bonus attaque
    VITESSE,  // bonus vitesse deplacement
    VIE,      // regen PV par tick
    SPAWN     // duplique les agents toutes les 5 sec
};

class Base {
private:
    int   id;
    float x, y, z;
    bool  capturee;
    int   equipe;
    float rayonCapture;
    int   regenParTour;
    float bonusMoral;
    int   toursDeCapture;
    TypeBase type;

    // ── Capture temporisee ───────────────────────────────────────────────
    float timerCapture;           // temps de capture en cours (0..10)
    int   equipeEnCapture;        // equipe qui tente la capture
    static constexpr float TEMPS_CAPTURE = 10.0f;

    // ── Spawn ────────────────────────────────────────────────────────────
    float timerSpawn;
    static constexpr float TEMPS_SPAWN = 5.0f;

public:
    Base();
    Base(int id, float x, float y, float z, TypeBase type = TypeBase::FORCE,
         bool cap = false, int eq = 0);
    ~Base();

    int      getId()             const { return id; }
    float    getX()              const { return x; }
    float    getY()              const { return y; }
    float    getZ()              const { return z; }
    bool     estCapturee()       const { return capturee; }
    int      getEquipe()         const { return equipe; }
    float    getRayonCapture()   const { return rayonCapture; }
    int      getRegenParTour()   const { return regenParTour; }
    float    getBonusMoral()     const { return bonusMoral; }
    int      getToursDeCapture() const { return toursDeCapture; }
    TypeBase getType()           const { return type; }
    float    getTimerCapture()   const { return timerCapture; }
    float    getProgressCapture() const { return timerCapture / TEMPS_CAPTURE; }
    int      getEquipeEnCapture() const { return equipeEnCapture; }
    float    getTimerSpawn()     const { return timerSpawn; }

    // Retourne true si la base vient d'etre capturee
    bool updateCapture(float dt, int equipePresente, bool ennemyPresent);

    // Retourne true si le spawn doit se declencher
    bool updateSpawn(float dt);

    void capturer(int nouvelleEquipe);
    void liberer();
    void incrementerTours();
    void resetTimerCapture();
};
#endif