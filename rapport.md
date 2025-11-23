# Lab04 - Gestion de ressources partagées

## Groupe

- Alberto de Sousa Lopes
- Nolan Evard

## Introduction au problème

Nous devons implémenter une simulation de parcours entre deux locomotives. Chaque locomotive suit un tracé qui lui est propre mais les deux locomotive doivent passer par une section commune du circuit, la **section partagée**.

Pour éviter des collisions entre les locomotives, nous devons synchroniser l'accès à cette section partagée à l'aide des mécanismes d'exclusions mutuelle vus en classe et selon les règles d'accès mentionnées dans la données (notamment en fonction de leurs directions).

Cette section partagée est une *resource partagée*, ses ressources doivent donc également être protégée contre les accès concurrents.

Il doit également y avoir un arrêt d'urgence permettant de stopper les locomotives à tout moment sans qu'elles puissent redémarrer.

## Choix d'implémentation

### Classe `SharedSection`

C'est dans cette classe où l'on va gérer les accès à la ressource critique qui est le tronçon partagé par les deux locomotives.

#### Attributs

- `PcoSemaphore mutex{1}`
    - Sert à protéger les resources critiques : free, isAlocoWaiting, waitingLocoDir, emergencyStop, cptErrors, accesssingLocoDir
    
- `PcoSemaphore sync{0}`
    - Sert à bloquer une locomotive qui essaie de rentrer dans la section partagée alors qu'une autre est déjà à l'intérieur
    
- `bool free`
    - Sert à indiquer si la section partagée est libre ou non
    
- `bool isAlocoWaiting`
    - Sert à savoir si une locomotive est en attente devant la section partagée et s'il faudra la `release()`
    
- `Direction waitingLocoDir`
    - La direction vers laquelle la locomotive en attente a pris. Servira à savoir s'il faudra `release()` la locomotive en attente, directement après le `leave()` de la locomotive parcourant la section partagée selon leur direction respective
    
- `bool emergency_stop = false`
    - Nous permet de savoir s'il faut arrêter toute les locomotives pour de bon
    
- `std::map<int, int> locoOrderALR`
    - Conteneur permettant de savoir si l'ordre des appels aux fonctions `access()`, `leave()` et `release()` a bien été respecté.
    
    - Schéma des valeurs a vérifier lors de l'entrée dans l'une des fonctions :
    
                          Access()->Leave()->Release()
            locoOrderALR =   0    ->   1   ->   2

- `int cptErrors`
    - Compteur d'erreurs réalisé par le développeur lors de l'usage des méthodes implémentées dans cette classe

- `std::map<int, Direction> accessingLocoDir`
    - Va être utilisé pour vérifier si la locomotive qui `leave()` va dans la même direction que lorsqu'elle a `access()`
    
#### Méthodes

Si un développeur souhaite implémenter le comportement des locomotives en utilisant nos méthodes, il devra faire en sorte de respecter un ordre d'appel sur les méthodes : `access()` --> `leave()` --> `release()`.

**access()**

Il y a des protections concurrentielles faites pour les ressources partagées : 

- cptErrors
- free
- isAlocoWaiting
- waitingLocoDir

Une locomotive ne peut avoir accès au tronçon partagé que si il est libre. Si il est, alors nous avons exécution normal sinon, la locomotive est mise en attente jusqu'à l'appel d'un `leave()` de la part de l'autre locomotive; elle ne redémarrera pas tout de suite, ceci pour éviter les hauts le cœur aux passagers dans le cas où l'une des locomotives sort au même moment où l'autre rentre dans le tronçon, ce qui évite de faire un arrêt et redémarrage de la locomotive en un temps très court.

Au niveau de la gestion des erreurs, on va vérifier que notre compteur d'ordre à bel et bien la bonne valeur, sinon cela signifie qu'on a pas appelé dans le bon ordre les méthodes d'accès à la section partagées (`access()`, `leave()` et `release()`).

**Mutex partagé**: Comme mentionné ci-dessous dans la section consacrée à la méthode `leave()`, les deux méthode partagent un mutex (qui donc sera partagé entre les deux threads des locomotives). C'est pour cette raison que dans cette méthode il y a un appel à `release()` "de trop".

**leave()**

Il y a des protections concurrentiels faites pour les ressources partagées : 

- cptErrors
- free
- isAlocoWaiting
- waitingLocoDir

La locomotive quitte le tronçon et à trois possibilités :

1. Il n'y a pas de locomotive en attente et donc on va juste indiquer que le tronçon est libre.

2. Une locomotive est en attente et **ne va pas** dans la même direction que la locomotive sortante. Dans ce cas, on va appeler la méthode `release()` tout de suite car nous n'avons pas besoin de laisser une marge de distance entre la locomotive sortante et la rentrante.

3. Une locomotive est en attente et **va** dans la même direction que la locomotive sortante. Dans ce cas, aucune action n'est réalisé, nous appelerons la méthode `release()` un peu plus loin dans le code principal pour laisser une marge de distance entre la locomotive entrante et la sortante.

Pour la gestion des erreurs, on va vérifier l'ordre d'appel des méthodes d'accès à la section partagée et en même temps vérifier que la locomotive qui part du tronçon va dans la même direction que lorsqu'elle est rentrée dans le tronçon.

**release()**

Il y a des protections concurrentielles faites pour les ressources partagées : 

- cptErrors
- isAlocoWaiting

Cette méthode permet de libérer une locomotive en attente et de reset notre conteneur qui nous permet de faire la gestion d'ordre si l'ordre a été respecté jusque là.

Pour les erreurs, on vérifie l'ordre lié aux appels des méthodes d'accès à la section partagée.

**Mutex partagé**: Comme nous l'avons vu en cours, nous avons utilisé un partage de mutex entre la méthode `release()` et la méthode `access()`. En effet lorsqu'il y a une locomotive en attente nous ne relâchons pas le mutex en libérant la locomotive en attente. Ce qui permet de garantir que la locomotive redémarre bien au même moment où l'ont dit qu'il n'y a plus de locomotive en attente. C'est donc le thread de la locomotive en attente qui va libérer le mutex une fois que la locomotive aura redémarré. C'est pour cette raison qu'à première vue il y a un appel à `release()j manquant dans cette méthode.

**stopAll()**

Comme nous l'avons compris, cette méthode doit permettre de s'assurer qu'aucune locomotive ne puisse accéder à la section critique si il y a un arrêt d'urgence.

Ceci serait notamment possible si, lors d'un arrêt d'urgence, nous avons une locomotive en attente d'accéder à la section partagée et l'autre proche de la sortie de la section partagée. Avec l'inertie, la locomotive sortante ne s'arrête pas directement et arrive sur le contact de sortie effectuant ainsi un appel à `release()` qui redémarrerait la locomotive en attente.

Pour éviter cela, nous avons utiliser un booléen d'arrêt d'urgence qui permet de vérifier si il y a eu un arrêt d'urgence avant de redémarrer la locomotive. En combinant cela avec la fonction d'arrêt d'urgence qui arrête les deux locomotives et qui fixe leur vitesses à `0`, elles ne peuvent pas redémarrer.

**nbErrors()**

Il y a une protection concurrentiel faites pour une ressource partagée : 

- cptErrors

Retourne le nombre d'erreurs faites lors de l'accès à la section partagée. Par exemple, si le développeur qui implémente la logique des locomotives appel jleave()` avant un `access()`, lorsqu'on appellera cette méthode, la valeur *1* sera retournée.

### Locomotivebehaviour

Cette classe permet de gérer le comportement des locomotives sur la maquette. Pour rendre cette classe la plus générique possible nous avons déclarer un certain nombre de structure permettant de représenter les informations nécessaires.

Voici les structures déclarées et nécessaires au bon fonctionnement de la classe.

#### `struct PoinEntreeSC`

Cette structure permet de représenter un point d'entrée d'une section critique. En effet une section critique a 2 point d'entrées et ce par locomotive comme chaque locomotive suit son propre tracé.

Le `contactExterne` est le premier ou le dernier contact (selon la direction de la loco) par lequel la locomotive va passer en entrant / sortant de la section critique (partagée). Il est utilisé pour relâcher une potentielle locomotive en attente d'accéder à la section critique (effectif si les deux locomotive vont dans la même direction).

A l'inverse le `contactInterne` représente l'entrée (ou la sortie selon le sens de la loco) physique de la section critique.

#### `struct ModifAiguillage`

Cette structure, comme son nom l'indique, est utilisée pour représenter la modification d'un aiguillage. Comme chaque locomotive suit son propre tracé, des aiguillages doivent être modifiés lorsque la locomotive entre dans la section critique pour qu'elle suive le bon tracé.

#### `struct SectionPartagee`

Cette structure contient les modifications d'aiguillage à faire pour une section critique (propre à chaque locomotive) ainsi que les points d'entrées de la section critique (également propres à chaque locomotives).

#### `struct Trace`

Représente le tracé d'une locomotive. Chaque locomotive a son propre tracé et un tracé contient sa section critique, le point de changement de sens et le nombre de tours que la locomotive parcourant le tracé fait avant de changer de sens. Ainsi chaque locomotive peut faire un nombre de tours différents avant de changer de sens.

#### Commentaires supplémentaires

Cette approche permet d'avoir un comportement le plus générique possible (pas de valeurs "en dur" dans le code de la classe). C'est l'utilisateur qui définit le tracé lors de la création des threads en passant le tracé en paramètre du constructeur de la classe.

## Paramètres de la simulation

Pour que notre implémentation fonctionne de façon optimale, nous avons utilisé (et donc modifié par rapport à l'origine dans le fichier `cppmain.cpp`) les paramètres suivants:

- Vitesses des deux locomotives: `7`

- Contact de changement de sens
    - Locomotive A: `5`
    - Locomotive B: `30`

- Nombre de tours avant changement de sens (pour les 2 locos): `3`

## Tests effectués

Les trois tests qui nous ont été donné, passent avec brio. Nous avons rajouté de nouveaux tests pour essayer de trouver des cas limites à nos implémentations. Puisque pas mal des tests vérifient si l'on utilise correctement les fonctions `access()`, `leave()` et `release()`, nous ferons référence respectivement à eux via ces acronymes : **A**, **L** et **R**. Des acronymes de directions seront aussi utilisé pour illustrer les sens des locomotives : **D1** et **D2**.

Tous les tests rajouté passent aussi avec brio, voici ce que nous testons en plus :

### TwoDifferentDirection_SerializesCorrectly

- Ordre :
    - loco1 : A(D1)-->L(D1)-->R
    - loco2 : A(D2)-->L(D2)

- Test 2 locomotives de sens opposé qui arrivent à accéder l'un après l'autre à la section partagée correctement.

### SecondLoco_LeaveWrongDirection_IsError

- Ordre :
    - loco1 : A(D1)-->L(D1)-->R
    - loco2 : A(D2)-->L(D1)

- Test qu'il y ait une erreur lorsque la 2ème locomotive fasse un `leave()` avec une direction différente de celle lors de l'`access()`

### LeaveWithoutAccess_IsError

- Ordre :
    - loco1 : L(D1)
    
- Test qu'il y ait une erreur lors de l'appel à `leave()` sans `access()` auparavant

### ReleaseWithoutLeave_IsError

- Ordre :
    - loco1 : A(D1)-->R

- Test qu'il y ait une erreur lorsqu'on oublie de mettre un `leave()` entre un `access()` et un `release()`

### ReleaseWithoutAccess_IsError

- Ordre :
    - loco1 : R

- Test qu'il y ait une erreur lorsqu'on fait un `release()` sans aucun appel auparavant

### ConsecutiveLeave_IsError

- Ordre :
    - loco1 : A(D1)-->L(D1)-->L(D1)

- Test qu'il y ait une erreur si 2 `leave()` consécutifs sont réalisés

### LeaveAfterRelease_IsError

- Ordre :
    - loco1 : A(D1)-->L(D1)-->R-->L(D1)
    
- Test la cohérence du compteur d'ordre lorsqu'il a fait une boucle (A-->L-->R). Va tester qu'il y ait une erreur même après avoir fait une boucle entière sans soucis

### ConsecutiveRelease_IsError

- Ordre :
    - loco1 : A(D1)-->L(D1)-->R-->R

- Test qu'il y ait une erreur si 2 `release()` consécutifs sont réalisés

## Tests sur simulateur

Nous avons fait des tests de cas limites via le simulateur. Ces tests ont bien été réalisé. 

Chaque tests ont été réalisé avec des vitesses de "7" pour chaque locomotive.

### Attente d'une seconde avant de redémarrer la locomotive en attente d'accéder à la section partagée

**Situation départ**

Une locomotive dans la section partagée et l'autre en attente d'y accéder.

**Action à faire**

Démarrer les deux locomotives en même temps.

**Résultat attendu**

La locomotive en attente, attends une seconde après que le release par la locomotive sortante ait été fait.

### Test d'inertie

**Situation départ**

On place deux locomotives à distance égale de leur entrée respective de la section partagée. Les directions des locomotives importe peu.

**Action à faire**

On les démarre en même temps.

**Résultat attendu**

L'une des locomotives s'arrête bien avant de passer son aiguillage.

### Deux locomotives à l'entrée de la section partagée avec directions opposées

**Situation départ**

On place deux locomotives devant l'entrée respective de la section partagée.

**Action à faire**

On les démarre en même temps.

**Résultat attendu**

L'une des locomotives s'arrête et l'autre continue. Donc pas deux locomotives dans la section partagées.


### Deux locomotives à l'entrée de la section partagée avec directions identique

**Situation départ**

On place deux locomotives devant l'entrée respective de la section partagée.

**Action à faire**

On les démarre en même temps.

**Résultat attendu**

L'une des locomotives s'arrête et l'autre continue. Donc pas deux locomotives dans la section partagées. La locomotive en attente n'est pas redémarré à la sortie physique de la section partagée de l'autre locomotive mais un peu plus tard pour laisser de la marge.

### Changement de sens

**Situation départ**

Pas de situation particulière pour ce test car le changement de sens doit se faire dans tous les cas.

**Action à faire**

Fixer dans la structure du tracé le nombre de tour "N" à faire avant le changement de sens et le contact sur lequel le changement doit être fait.

Démarrer les deux locomotives.

**Résultat attendu**

La locomotive fait bien "N" tours avant de changer de sens au contact spécifié dans la structure du tracé.

### Arrêt d'urgence classique

**Situation départ**

Pas de situation particulière mais les locomotives doivent être en fonction.

**Action à faire**

Presser le bouton d'arrêt d'urgence.

**Résultat attendu**

Toutes les locomotives s'arrêtent et il n'est pas possible de les redémarrer.

### Arrêt d'urgence cas limite

**Situation départ**

Une locomotive est proche de sortir de la section partagée.

L'autre est arrêtée en attente de pouvoir rentrer dans la section partagée.

Les deux locomotives sont à l'arrêt.

**Action à faire**

Démarrer les locomotives.

Presser le bouton d'arrêt d'urgence de tel sorte que l'inertie de la locomotive sortante release la locomotive bloquée.

**Résultat attendu**

La locomotive bloquée ne doit pas redémarrer.

L'autre locomotive s'arrête également.

Il n'est pas possible que les locomotives redémarrent.
