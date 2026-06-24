/*
 * Contrôleur d'Injecteur Moteur 12V avec Arduino Uno
 * Système de commande avec durée configurable
 * 
 * Fonctionnalités:
 * - Bouton de marche/arrêt pour l'injecteur
 * - Durée d'injection configurable (par interface Serial)
 * - Arrêt automatique après la durée définie
 * - LED d'indicateur d'état
 * - Interface de paramétrage en temps réel
 */

// ============ CONFIGURATION DES PINS ============
const int INJECTEUR_PIN = 5;    // Pin PWM pour commander l'injecteur (MOSFET/Relais)
const int BUTTON_MARCHE = 8;    // Bouton de marche
const int BUTTON_ARRET = 9;     // Bouton d'arrêt
const int LED_ETAT = 13;        // LED d'indicateur d'état

// ============ VARIABLES GLOBALES ============
unsigned long dureInjection = 10000;  // Durée par défaut: 10 secondes (ms)
unsigned long tempsDemarrage = 0;     // Moment du démarrage de l'injection
boolean injecteurActif = false;       // État de l'injecteur
boolean systemActive = true;          // Autorisation de fonctionnement

// Debouncing des boutons
const int DELAI_DEBOUNCE = 50;
unsigned long dernierAppuiMarche = 0;
unsigned long dernierAppuiArret = 0;

void setup() {
  // Configuration des pins
  pinMode(INJECTEUR_PIN, OUTPUT);
  pinMode(BUTTON_MARCHE, INPUT_PULLUP);
  pinMode(BUTTON_ARRET, INPUT_PULLUP);
  pinMode(LED_ETAT, OUTPUT);
  
  // Initialisation sécurisée
  digitalWrite(INJECTEUR_PIN, LOW);
  digitalWrite(LED_ETAT, LOW);
  
  // Communication série
  Serial.begin(9600);
  
  // Affichage du menu au démarrage
  afficherMenu();
}

void loop() {
  // Gestion des boutons physiques
  gererBoutons();
  
  // Gestion automatique de l'arrêt de l'injecteur
  if (injecteurActif) {
    unsigned long tempsEcoule = millis() - tempsDemarrage;
    
    // Vérifier si la durée est dépassée
    if (tempsEcoule >= dureInjection) {
      arreterInjecteur();
    } else {
      // Afficher le temps restant chaque seconde
      if (tempsEcoule % 1000 < 10) {
        unsigned long tempsRestant = dureInjection - tempsEcoule;
        Serial.print("⏱  Temps restant: ");
        Serial.print(tempsRestant / 1000);
        Serial.println(" sec");
      }
    }
  }
  
  // Lecture des commandes série
  if (Serial.available() > 0) {
    String commande = Serial.readStringUntil('\n');
    commande.trim();
    if (commande.length() > 0) {
      traiterCommande(commande);
    }
  }
  
  delay(10);
}

// ============ GESTION DES BOUTONS PHYSIQUES ============
void gererBoutons() {
  // Bouton MARCHE
  if (digitalRead(BUTTON_MARCHE) == LOW) {
    if (millis() - dernierAppuiMarche > DELAI_DEBOUNCE) {
      if (!injecteurActif && systemActive) {
        demarrerInjecteur();
        Serial.println("\n► BOUTON MARCHE pressé");
      }
      dernierAppuiMarche = millis();
    }
  }
  
  // Bouton ARRÊT
  if (digitalRead(BUTTON_ARRET) == LOW) {
    if (millis() - dernierAppuiArret > DELAI_DEBOUNCE) {
      if (injecteurActif) {
        arreterInjecteur();
        Serial.println("\n■ BOUTON ARRÊT pressé");
      }
      dernierAppuiArret = millis();
    }
  }
}

// ============ DÉMARRER L'INJECTEUR ============
void demarrerInjecteur() {
  injecteurActif = true;
  tempsDemarrage = millis();
  
  // Activation de la sortie
  digitalWrite(INJECTEUR_PIN, HIGH);
  digitalWrite(LED_ETAT, HIGH);
  
  Serial.println("\n╔════════════════════╗");
  Serial.println("║  INJECTEUR ACTIF   ║");
  Serial.println("╚════════════════════╝");
  Serial.print("⏱  Durée: ");
  Serial.print(dureInjection / 1000);
  Serial.println(" secondes");
  Serial.println();
}

// ============ ARRÊTER L'INJECTEUR ============
void arreterInjecteur() {
  injecteurActif = false;
  
  // Désactivation de la sortie
  digitalWrite(INJECTEUR_PIN, LOW);
  digitalWrite(LED_ETAT, LOW);
  
  Serial.println("\n╔════════════════════╗");
  Serial.println("║  INJECTEUR ARRÊTÉ  ║");
  Serial.println("╚════════════════════╝\n");
}

// ============ TRAITEMENT DES COMMANDES SÉRIE ============
void traiterCommande(String cmd) {
  cmd.toUpperCase();
  
  // Commande: MARCHE
  if (cmd == "MARCHE" || cmd == "START" || cmd == "ON") {
    if (!injecteurActif && systemActive) {
      demarrerInjecteur();
    } else if (injecteurActif) {
      Serial.println("⚠  L'injecteur fonctionne déjà!");
    }
  }
  
  // Commande: ARRÊTE
  else if (cmd == "ARRET" || cmd == "STOP" || cmd == "OFF") {
    if (injecteurActif) {
      arreterInjecteur();
    } else {
      Serial.println("ℹ  L'injecteur est déjà arrêté");
    }
  }
  
  // Commande: TEMPS (définir la durée d'injection)
  else if (cmd.startsWith("TEMPS:")) {
    String valeur = cmd.substring(6);
    unsigned long nouvelleDuree = valeur.toInt();
    
    if (nouvelleDuree > 0 && nouvelleDuree <= 600000) {  // Max 10 minutes
      dureInjection = nouvelleDuree;
      Serial.print("✓ Durée d'injection définie à: ");
      Serial.print(dureInjection / 1000);
      Serial.println(" secondes");
    } else {
      Serial.println("✗ Erreur: Valeur invalide (1-600000 ms)");
      Serial.println("  Exemple: TEMPS:5000");
    }
  }
  
  // Commande: PUISSANCE (vitesse PWM 0-255)
  else if (cmd.startsWith("PUISSANCE:")) {
    String valeur = cmd.substring(10);
    int puissance = valeur.toInt();
    
    if (puissance >= 0 && puissance <= 255) {
      if (injecteurActif) {
        analogWrite(INJECTEUR_PIN, puissance);
        Serial.print("✓ Puissance définie à: ");
        Serial.print(puissance);
        Serial.println("/255");
      } else {
        Serial.println("⚠  Démarrez l'injecteur d'abord!");
      }
    } else {
      Serial.println("✗ Valeur invalide (0-255)");
    }
  }
  
  // Commande: ETAT
  else if (cmd == "ETAT" || cmd == "STATUS") {
    afficherEtat();
  }
  
  // Commande: AIDE
  else if (cmd == "AIDE" || cmd == "HELP") {
    afficherMenu();
  }
  
  // Commande inconnue
  else {
    Serial.print("✗ Commande inconnue: ");
    Serial.println(cmd);
    Serial.println("  Tapez AIDE pour l'aide");
  }
}

// ============ AFFICHAGE DU MENU D'AIDE ============
void afficherMenu() {
  Serial.println("\n");
  Serial.println("╔══════════════════════════════════════╗");
  Serial.println("║  CONTRÔLEUR D'INJECTEUR MOTEUR 12V   ║");
  Serial.println("║        Arduino Uno - v1.0            ║");
  Serial.println("╚══════════════════════════════════════╝");
  Serial.println();
  Serial.println("📋 COMMANDES DISPONIBLES:");
  Serial.println("  • MARCHE        → Démarrer l'injecteur");
  Serial.println("  • ARRET         → Arrêter l'injecteur");
  Serial.println("  • TEMPS:[ms]    → Définir la durée (ex: TEMPS:5000)");
  Serial.println("  • PUISSANCE:[0-255] → Régler la puissance");
  Serial.println("  • ETAT          → Afficher l'état actuel");
  Serial.println("  • AIDE          → Afficher ce menu");
  Serial.println();
  Serial.println("🔘 BOUTONS PHYSIQUES:");
  Serial.println("  • Pin 8  → Bouton MARCHE");
  Serial.println("  • Pin 9  → Bouton ARRÊT");
  Serial.println();
  Serial.println("⚙️  CONFIGURATION ACTUELLE:");
  afficherEtat();
}

// ============ AFFICHAGE DE L'ÉTAT ============
void afficherEtat() {
  Serial.println("┌──────────────────────────────────────┐");
  Serial.print("│ État injecteur: ");
  if (injecteurActif) {
    Serial.println("EN MARCHE           │");
  } else {
    Serial.println("ARRÊTÉ              │");
  }
  
  Serial.print("│ Durée configurée: ");
  Serial.print(dureInjection / 1000);
  Serial.println(" sec              │");
  
  if (injecteurActif) {
    unsigned long tempsRestant = dureInjection - (millis() - tempsDemarrage);
    Serial.print("│ Temps restant: ");
    Serial.print(tempsRestant / 1000);
    Serial.println(" sec                │");
  }
  
  Serial.println("└──────────────────────────────────────┘");
  Serial.println();
}

// ============ FONCTION DE SÉCURITÉ ============
void couperSecurite() {
  // Cette fonction peut être appelée en cas d'erreur
  if (injecteurActif) {
    arreterInjecteur();
    Serial.println("⚠️  ARRÊT D'URGENCE ACTIVÉ!");
  }
}
