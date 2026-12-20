# Thermostat Aldes 35700023 en Zigbee (XIAO nRF52840 + 2 PC817)

Chaque commande **ON** envoyee depuis Jeedom = **un cran** (0,5 degre).
Le module reveille l'ecran tout seul si besoin, fait l'appui, puis repasse a OFF.
Plus besoin de sequence avec pauses dans les scenarios.

## 1. Avant tout (sans Zigbee)
- Mesurer les 2 fils de chaque bouton au multimetre : un fil a ~3 V, l'autre a 0 V au repos.
- Court-circuiter brievement les 2 fils d'un bouton avec un fil : le thermostat doit reagir.
- Chronometrer combien de temps l'ecran reste allume apres un appui.
  Mettre une valeur un peu plus courte dans ECRAN_ALLUME_MS (types_on_off.cpp).

## 2. Generer le firmware

Automatique : chaque push sur la branche `thermostat-aldes` compile le firmware.
Onglet Actions > "Firmware thermostat Aldes" > dernier run > Artifacts > thermostat_aldes_uf2.

En local (si besoin) :
1. Installer Go, VS Code et l'extension nRF Connect avec le SDK v2.9.2.
2. `git clone -b thermostat-aldes https://github.com/anthopocket/zigbee_home.git`
   (les fichiers types_on_off modifies sont deja dans templates/src)
3. Depuis la racine du depot :
   `go run ./cmd/zigbee_home --config ./thermostat_aldes/zigbee.yaml firmware --workdir ./thermostat_aldes build --only-generate`
4. Ouvrir le dossier `thermostat_aldes` dans VS Code, extension nRF Connect,
   "Create new build configuration", carte `xiao_ble`, puis Build.
5. Recuperer `build/.../zephyr.uf2`.

## 3. Flasher
Piles debranchees. USB-C, double appui rapide sur RST : un lecteur s'ouvre.
Glisser le fichier .uf2 dedans.

## 4. Jeedom (JeeZigbee)
Inclusion, puis 2 commandes : etat endpoint 1 (Bouton +) et endpoint 2 (Bouton -).
- Monter de 1 degre : envoyer ON deux fois sur Bouton +.
- Le module garde les appuis en file : on peut envoyer plusieurs ON de suite.
- Delai : jusqu'a 2 s avant l'appui (le module se reveille toutes les 2 s).
