------------------------
Purpose of SampleEnclave
------------------------
Ce projet montre comment utiliser Intel(R) SGX SDK pour :
- Initialiser et détruire une enclave
- Créer des ECALLs et OCALLs simples
- Générer une paire de clés RSA-3072 dans l’enclave
- Exporter la clé publique au format PEM côté application

------------------------------------
Comment compiler et exécuter ce projet
------------------------------------
1. Installez le SDK Intel(R) SGX pour Linux.
2. Clé de test pour l’enclave (deux options) :
    a. Installez openssl, le projet générera automatiquement une clé de test <Enclave_private_test.pem> lors de la compilation.
    b. Placez votre propre clé privée RSA 3072 bits nommée <Enclave_private_test.pem> dans le dossier <Enclave>.
3. Préparez l’environnement :
    $ source ${sgx-sdk-install-path}/environment
4. Compilez le projet :
    a. Mode simulation (par défaut, debug) :
        $ make SGX_MODE=SIM
    b. Mode hardware (si disponible) :
        $ make SGX_MODE=HW
5. Exécutez l’application :
    $ ./app
6. Pour nettoyer le projet :
    $ make clean

------------------------------------------
Paramètres de configuration de l’enclave
------------------------------------------
- StackMaxSize, HeapMaxSize : tailles maximales de la pile et du tas dans l’enclave.
- TCSNum : nombre de threads statiques.
- DisableDebug : mettez à 1 pour désactiver le debug en production.

-------------------------------------------------
Fonctionnement du projet
-------------------------------------------------
- L’application lance l’enclave, génère une paire de clés RSA-3072 dans l’enclave, récupère la clé publique et l’affiche au format PEM.
- La clé privée ne quitte jamais l’enclave.

-------------------------------------------------
Dépendances
-------------------------------------------------
- Intel SGX SDK
- OpenSSL (pour l’affichage PEM côté application)

-------------------------------------------------
Remarques
-------------------------------------------------
- En mode simulation, la génération de clé peut être moins sécurisée qu’en mode hardware.
- La clé publique doit être différente à chaque exécution.
