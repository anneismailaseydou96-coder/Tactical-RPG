// ============================================================================
// BASE.CPP
// ============================================================================
#include "Base.h"
#include <iostream>

Base::Base()
    : id(0), x(10), y(15), z(0), capturee(false), equipe(0),
      rayonCapture(2.5f), regenParTour(5), bonusMoral(1.10f), toursDeCapture(0),
      type(TypeBase::FORCE), timerCapture(0.0f), equipeEnCapture(0),
      timerSpawn(0.0f) {}

Base::Base(int id, float x, float y, float z, TypeBase type, bool cap, int eq)
    : id(id), x(x), y(y), z(z), capturee(cap), equipe(eq),
      rayonCapture(2.5f), regenParTour(5), bonusMoral(1.10f), toursDeCapture(0),
      type(type), timerCapture(0.0f), equipeEnCapture(0),
      timerSpawn(0.0f) {}

Base::~Base() {}

// Retourne true si la base vient d'etre nouvellement capturee ce tick
bool Base::updateCapture(float dt, int equipePresente, bool ennemyPresent) {
    // Si ennemi present → capture bloquee, timer gele
    if (ennemyPresent) return false;

    // Personne dans le rayon ou deja capturee par cette equipe
    if (equipePresente == 0 || equipePresente == equipe) {
        timerCapture = 0.0f;
        equipeEnCapture = 0;
        return false;
    }

    // Un agent ennemi tente la capture
    if (equipeEnCapture != equipePresente) {
        // Changement d'equipe qui capture → reset
        timerCapture = 0.0f;
        equipeEnCapture = equipePresente;
    }

    timerCapture += dt;
    if (timerCapture >= TEMPS_CAPTURE) {
        capturer(equipePresente);
        timerCapture = 0.0f;
        equipeEnCapture = 0;
        timerSpawn = 0.0f;
        return true;
    }
    return false;
}

// Retourne true si un spawn doit se declencher
bool Base::updateSpawn(float dt) {
    if (!capturee || equipe == 0 || type != TypeBase::SPAWN) return false;
    timerSpawn += dt;
    if (timerSpawn >= TEMPS_SPAWN) {
        timerSpawn = 0.0f;
        return true;
    }
    return false;
}

void Base::capturer(int nouvelleEquipe)
    {
        capturee = true;
        equipe = nouvelleEquipe;
        toursDeCapture = 0;
        std::string typeStr = (type==TypeBase::FORCE)   ? "FORCE"   :
                              (type==TypeBase::VITESSE)  ? "VITESSE" :
                              (type==TypeBase::VIE)      ? "VIE"     : "SPAWN";
        std::cout << "[MAP] Base " << id << " [" << typeStr 
                  << "] capturee par equipe " << equipe << "!" << std::endl;
    }

void Base::liberer()
    {
        capturee = false;
        equipe = 0;
        toursDeCapture = 0;
        std::cout << "[MAP] Base " << id << " contestee → neutre" << std::endl;
    }

void Base::incrementerTours() {
    if (capturee && equipe != 0) toursDeCapture++;
}

void Base::resetTimerCapture() {
    timerCapture = 0.0f;
    equipeEnCapture = 0;
}