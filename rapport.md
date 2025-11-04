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
