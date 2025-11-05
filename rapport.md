# Lab03 - Gestion d'accès concurrents

Auteurs : Nolan Evard, Alberto de Sousa Lopes

## Introduction au problème

Nous devons développer une simulation non-exhaustive du système hospitalier d'une ville.

Nous avons à disposition des fichiers implémentant déjà une bonne partie du système. Il est de notre devoir, de terminer les différentes méthodes implémentée par les diverses classes (ambulance, clini, hospital, insurance, seller et supplier) et de faire en sorte qu'elle fonctionne avec des accès concurrents.

## Choix d'implémentation

Nous savons grâce au code déjà créé, qu'il y a un thread par instance d'objet. Donc, nous avons dû trouver les points d'entrées que peuvent avoir les différents threads dans une seule instance d'un objet. Suite à ça, nous obtenons comme information, quelles variables, tableau, etc... peuvent être susceptible d'avoir des erreurs de concurrence.

### Classe hospital

- transfer(...)
- pay(...)

Sont les deux méthodes qui peuvent être accéder par un autre thread. De part notre implémentation, nous devons donc protéger les lectures et écriture à `money`, `stocks[ItemType::SickPatient]`, `stocks[ItemType::RehabPatient]` et `rehabPatients`.

Pour faire la gestion du temps de réhabilitation d'un patient, nous avons utilisé une `deque` pour avoir une `FIFO` avec un `RandomAccessIterator`. La `FIFO` nous permet d'ajouter des patients au début, caractérisé par son nombre de jour restant avant sa libération, et de les retirer en fin de file lorsqu'ils ont atteint le dernier jour. Le `RandomeAccessIterator` nous permets de faire une décrémentation du jour restant pour un patient à l'hôpital.

Nous avons décidé d'envoyer les patients malades vers des cliniques aléatoire.

### Classe clinic

- transfer(...)
- pay(...)

Sont les deux méthodes qui peuvent être accéder par un autre thread. De part notre implémentation, nous devons donc protéger les lectures et écriture à `money`, `stocks[ItemType::SickPatient]` et `unpaidBills`.

Pour `orderResources()`, nous avons pris la décision de commander uniquement s'il n'y a plus de matériel et s'il n'y en a plus, alors on en commande qu'un seul.

Pour `sendPatientsToRehab`, nous envoyons tous les patients en réhabiliation dans un ou plusieurs hôpitaux selon la place disponible dans ces derniers.

### Classe Ambulance

- sendPatients(...)
- pay(...)

Sont les deux méthodes à protéger avec des mutex.

Dans la méthode `sendPatients(...)`, il faut protéger les accès à `stocks[ItemType::SickPatient]` et `money`. Cependant, comme l'unique méthode qui peut décrémenter le nombre de patients et l'argent d'une ambulance est `sendPatients(...)`, il n'est pas nécessaire de vérifier si le transfert est toujours possible de retour après l'appel à un autre acteur (thread). En effet comme il est imposé qu'un thread ne peut pas détenir plus de deux mutex en même temps, il pourrait y avoir nécessité de refaire la vérification après l'appel si un autre thread pouvait modifier les variables en question. Mais dans notre cas, ce n'est pas nécessaire.

La méthode `pay(...)` doit protéger l'accès à `money` comme un thread ambulance peut recevoir plusieurs paiements en même temps.

### Classe Insurance

- invoice(...)
- payBills(...)

Sont les deux méthodes à protéger avec des mutex dans la classe `Insurance`.

Dans la méthode `invoice(...)`, il faut protéger l'accès à `unpaidBills` car plusieurs threads peuvent envoyer des factures en même temps.

La méthode `payBills(...)` doit protéger l'accès à `unpaidBills` également mais pas à `money` car les opérations concernant l'argent sont faites séquentiellement dans chaque instance. Il n'y jamais plusieurs threads qui modifient l'argent d'une même instance en même temps.

Cependant, dans la méthode `payBills(...)`, il faut protéger toute la boucle qui parcourt les factures impayées car il est possible qu'un autre thread ajoute une facture et fait donc grandir le vector `unpaidBills` pendant l'itération. Hors quand un `std::vector` grandit, il peut réallouer son espace mémoire, rendant les itérateurs invalides et causant un `core dump` (expérience vécue).

C'est pour cette même raison que nous n'avons pas besoin de protéger l'accès à `money` dans la méthode `receiveContributions(...)`.

### Classe Supplier

- attemptToProduceResource(...)
- buy(...)
- pay(...)

Sont les trois méthodes à protéger avec des mutex dans la classe `Supplier`.

Dans la méthode `attemptToProduceResource(...)`, il faut protéger l'accès à `stocks` et `money` car d'autres threads peuvent tenter d'acheter des ressources ou de payer leur facture en même temps.

Dans la méthode `buy(...)`, il faut protéger l'accès à `stocks` car plusieurs threads peuvent tenter d'acheter des ressources en même temps.

La méthode `pay(...)` doit protéger l'accès à `money` car plusieurs threads peuvent tenter de payer une facture en même temps.

## Tests effectués

Tous les tests donnés passent avec brio. Voici les différents tests réalisé pour chaque classes.

### test_hospital

- Réception de patient malade uniquement si les fonds le permettent et des lits sont disponible.
- Réception de patient en réhabilitation avec simulation de jours qui passent pour les libérer et faire payer l'assurance des patients.
- Paiement des infirmières. Vérification que les fonds de l'hôpital en question ont baissé et que le nombre d'employé payé à bel et bien augmenté.
- Transfert de patient malades vers des cliniques. Vérification que le nombre de patient à diminuer après le transfert et qu'une facture vers l'assurance à été envoyé (check des fonds).
- Test la méthode `pay(...)` qu'elle soit "thread safe".
- Petite simulation d'un hôpital qui est en "marche" pendant 5 jours. Vérification en fin du nombre de patient malades et en réhabiliation dans l'hôpital et le montant de fin.

### test_clinic

Information importante : il faut avoir implémenté `Supplier` pour faire fonctionner certains des tests.

- Commander des resources et vérification que les stocks de la clinic se soient mis à jour et ceux du supplier aussi.
- Traitement d'un patient et vérification de la décrémentation des stocks de la clinique ; vérification que le patient malade soit devenu un patient en réhabilitation et vérification que le médecin se soit bien fait payer.
- Traitement d'un patient mais échoue car pas assez de fonds dans la clinique
- Envoie d'un patient en réhabiliation vers un hôpital pour sa covalescence. Vérification que les patients en question ont bien été envoyé et qu'une facture à été donné envers les assurances des patients (check de l'incrémentation des fonds de la clinique).
- Test qu'on ne puisse transférer que des patients malades vers une clinique et uniquement si la clinique n'est pas endetté et qu'elle n'a pas des factures en attente.
- Paiement des factures mais uniquement lorsqu'assez de fonds.
- Test qu'une clinique ne peut pas recevoir de facture et ne peut pas acheter du matériel sans passer par un `Supplier`.
- Test la méthode `pay(...)` qu'elle soit "thread safe".
- Petite simulation d'une clinique en "marche" pendant 5 jours. Vérification en fin, la logique de simulation en regardant qu'on a bien traité un certain nombre de patient et que les fonds de la clinique ont bien été mis à jour.

### test_ambulance

- Envoi de patients vers un hôpital si fonds suffisants pour le salaire et patients disponibles. Vérification de la baisse du nombre de patients, de l’admission à l’hôpital et de la variation des fonds.
- Échec de l’envoi s’il n’y a pas de patients ou pas assez d’argent pour payer le salaire.
- Vérification du delta des fonds: delta = -salaire + (patients transférés × prix du transport).
- `pay(...)` augmente les fonds et est thread-safe (accumulation correcte avec plusieurs threads).
- Les méthodes non supportées (`buy`, `transfer`, `invoice`) lèvent une exception.

### test_supplier

- `sellsResource(...)` correspond au catalogue (vrai pour les ressources vendues, faux sinon).
- `buy(...)` retourne 0 si stock insuffisant; sinon décrémente le stock et renvoie la facture correcte (quantité × coût unitaire).
- `pay(...)` augmente les fonds et est thread-safe (accumulation correcte en concurrence).
- `run()` produit des ressources quand les fonds sont suffisants au fil des jours et comptabilise le paiement des employés par jour.

### test_insurance

- `invoice(...)` empile les factures; `payBills()` ne paie que si les fonds sont suffisants, puis crédite les bénéficiaires et décrémente l’argent de l’assurance.
- Facturation concurrente: plusieurs threads ajoutent des factures; un paiement ultérieur règle tout et ramène les fonds à zéro si le total correspond.
- `run()` paie en boucle jour après jour: sans fonds, rien n’est payé; après crédit et nouvelle journée, toutes les factures en attente sont réglées; le solde restant est correct.

