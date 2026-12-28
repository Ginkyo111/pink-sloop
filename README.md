# PINK SLOOP by Ginkyo

![Le simulateur Pink Sloop](docs/images/pink-sloop.png)

Un firmware modifié et **non officiel** pour le petit synthé **M-VAVE FM-1**, avec son application Android. Il est construit sur [SLOOP 2.8.5](https://github.com/isod89/sloop-fm1).

## Le firmware

- Interface colorée et animée, trois thèmes (ROSE, OCEAN, LAVA)
- Deux visualiseurs plein écran : PANTHERE et ROUTE
- Touches rétroéclairées, avec un niveau pour jouer en plein jour
- Un morceau house de départ, et tous les sons de SLOOP

## L'application Android

- Un simulateur de la FM-1, jouable sans la machine
- L'installation du firmware en USB, depuis le téléphone, avec vérification du fichier
- Le son de la FM-1 sur une enceinte Bluetooth, un casque ou le téléphone, même écran éteint
- L'écran, les touches et les boutons de la vraie FM-1 en direct
- Les touches et les boutons de l'écran jouent sur la vraie FM-1
- L'aide à la connexion, avec une alerte quand l'OTG est désactivé
- La sauvegarde et la restauration des morceaux, proposées avant chaque installation
- L'enregistrement du son de la FM-1 (WAV)
- Un créateur de morceaux : 73 styles, batterie, basse, accords et mélodie, à écouter puis à mettre sur la FM-1
- Un studio : motifs, réglages des sons, mixage et tes propres échantillons, au doigt, sur la FM-1 ou sur le simulateur
- Des banques de sons libres à écouter et à mettre sur la FM-1, et l'ouverture des fichiers .syx de DX7
- L'export MIDI des motifs
- Les gammes éclairées, quatre leçons (rythme, basse, accords, morceau) et l'aide de chaque bouton
- Un clavier MIDI Bluetooth ou USB joue sur la FM-1
- Six morceaux à essayer, à mettre dans une section de la FM-1
- Dix langues, choisies d'après le téléphone ou dans les réglages
- Une page qui vérifie que tout marche avec ta FM-1, et une interface qui évite les coins arrondis de l'écran
- Le jour et la nuit comme dehors, selon ton fuseau horaire
- Elle se met à jour toute seule

## Télécharger

Dans [Releases](../../releases) :

- `pink-sloop-simulateur.apk` : l'application (versions `apk-…`)
- `pink-sloop.fwsc` : le firmware (versions `build-…`), aussi proposé dans l'application

## Avant d'installer

**Expérimental** : fais une sauvegarde de ton travail, et installe à tes risques. Si la FM-1 ne démarre plus, allume-la en tenant **OCT−** seul, puis réinstalle SLOOP 2.8.5.

Pour revenir au firmware d'origine, utilise le programme de M-VAVE. Ce projet n'est pas lié à M-VAVE.

## En savoir plus

- [Documentation de SLOOP](README-SLOOP.md)
- [Le simulateur et l'application](simulator/README.md)
- [Compiler](BUILDING.md)

*Pink Sloop is an unofficial, modified build of SLOOP 2.8.5 for the M-VAVE FM-1 synth, with an Android app (simulator, USB installer, live view, Bluetooth sound). The packages are built from this source by GitHub Actions.*

## Licence et crédits

GPL-3.0 (voir [LICENSE](LICENSE)). D'après SLOOP (isod89) et [Felucca](https://github.com/hugelton/Felucca) (Leo Kuroshita / Hügelton Instruments). Police d'écran : Source Sans 3 (SIL OFL 1.1).
