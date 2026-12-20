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

En local sur Windows, sans GitHub (WSL) :
1. PowerShell en administrateur : `wsl --install`, redemarrer, creer l'utilisateur Ubuntu.
2. Dans le terminal Ubuntu :
   `git clone -b thermostat-aldes https://github.com/anthopocket/zigbee_home.git`
   `cd zigbee_home`
   `bash thermostat_aldes/build.sh`
3. 1re fois : 20-30 min. Le fichier est copie dans `C:\Users\Public\thermostat_aldes.uf2`.
4. Apres une modif (ex. ECRAN_ALLUME_MS) : relancer `bash thermostat_aldes/build.sh` (~2 min).

## 3. Flasher
Piles debranchees. USB-C, double appui rapide sur RST : un lecteur s'ouvre.
Glisser le fichier .uf2 dedans.

## 4. Jeedom (JeeZigbee)
Inclusion, puis 2 commandes : etat endpoint 1 (Bouton +) et endpoint 2 (Bouton -).
- Monter de 1 degre : envoyer ON deux fois sur Bouton +.
- Le module garde les appuis en file : on peut envoyer plusieurs ON de suite.
- Delai : jusqu'a 2 s avant l'appui (le module se reveille toutes les 2 s).
