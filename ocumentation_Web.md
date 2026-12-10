# Interface Web de supervision

L'ESP32-S3 héberge un serveur Web accessible par Wi-Fi.

L'interface affiche :
- L'état des feux de circulation.
- L'état des feux piétons.
- La phase actuelle et le temps restant.
- Les demandes des boutons physiques PB0 à PB7.
- L'état du moniteur de conflit.
- L'état du passage d'urgence.

L'interface ne commande pas directement les feux.

Les fichiers HTML, CSS et JavaScript sont séparés
et stockés dans LittleFS.
