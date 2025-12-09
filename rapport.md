# Lab05 - Gestion de ressources par moniteurs Mesa

Auteurs : Alberto de Sousa Lopes, Nolan Evard

## Introduction au problème

Nous devons implémenter une simulation d'emprunt de vélo de différents types pour des personnes dans des sites contenant un certains nombre de vélo disponible et faire la gestion du stock de ces sites.

Pour réaliser la gestion de stocks de vélos sur les différents sites existant, nous allons utiliser des moniteurs Mesa.

## Choix d'implémentation

### `bikestation.h/cpp`

C'est dans ces fichiers que l'on va gérer les stocks des vélos avec des moniteurs Mesa.

#### Attributs

- `PcoConditionVariable bikeEmpty` : sert à faire attendre les personnes essayant d'obtenir un vélo alors qu'il n'y en a plus
- `PcoConditionVariable bikeFull` : sert à faire attendre les personnes essayant de ranger leur vélo alors qu'il n'y a plus de place
- `mutable PcoMutex mutex` : sert à avoir une exclusion mutuel. le `mutable` nous permet d'utiliser les mutex dans des méthodes dites "const", autrement le compilateur ne nous laisse pas compiler car lorsqu'on fait un `mutex.lock()` et `mutex.unlock()`, c'est comme si on modifiait l'état de l'objet `mutex`
- `uint64_t nextPutTicket` : sert à attribuer à une personne un numéro unique pour gérer l'ordre de passage lorsqu'il veut déposer son vélo
- `uint64_t ticketBeingServedPut` : sert à savoir quel numéro unique (personne) ,obtenu via `nexPutTicket`, à le droit de déposer son vélo
- `uint64_t nextGetTicket` : sert à attribuer à une personne un numéro unique pour gérer l'ordre de passage lorsqu'il veut prendre un vélo
- `uint64_t ticketBeingServedGet` : sert à savoir quel numéro unique (personne) ,obtenu via `nexGetTicket`, à le droit de prendre un vélo

#### Méthodes

Pour garantir un ordre de passage chez les personnes qui viennent déposer et prendre des vélos, nous utilisons un système de tickets. À chaque nouvel arrivé d'une personne, un ticket avec un numéro unique discret est généré permettant de savoir dans quel ordre les personnes sont arrivées et ainsi donner une priorité aux personnes ayant reçu leur numéro avant d'autres. Cela ressemble aux système de tickets d'ordre lors d'une command faites dans un fast-food par exemple.

Pour plus d'informations sur les méthodes qui suivent, référez vous aux commentaires dans le fichier correspondant `bikestations.h` ou `bikestations.cpp`.

Lorsque `ending()` est appelé, tous les threads en attentes sont réveillés et pourront sortir de leur fonction grâce à une condition qui vérifie si cette fonction a été appelée.

- `putBike()` : une personne peut déposer son vélo pour autant qu'il n'y ait personne devant lui en attente et que le site soit rempli. Nous utilisons un moniteur de Mesa pour gérer ces deux conditions. Un système de ticket pour les personnes venant déposer leur vélo est implémenté
- `popBikeType()` : sert à trouver un type de vélo spécifique, le retirer du stock du site et le retourner
- `getBike()` : sert à obtenir un vélo pour autant qu'il y ait un vélo du type souhaité et que ce soit son tour de passage. Nous utilisons un moniteur de Mesa pour gérer ces deux conditions. Un système de ticket pour les personnes venant prendre un vélo est implémenté
- `addBikes()` : un mutex est utilisé dans cette fonction pour protéger les données liées aux vélos du site. La méthode permet de déposer plusieurs vélos et ce sans dépasser la capacité max du site. Le reste des vélos qui n'ont pas pu être déposé sont retournés
- `getBikes()` : un mutex est utilisé dans cette fonction pour protéger les données liées aux vélos du site. La méthode permet de prendre plusieurs vélos dans l'ordre des types de vélo en commençant par les plus vieux et ce, jusqu'à ce qu'il n'y ait plus de vélo dans le site ou bien lorsque le nombre de vélo, à prendre, voulu est atteint. Le reste des vélos qui n'ont pas pu être pris sont retournés
- `countBikesOfType()` : mutex utilisé pour protégé le stock de vélo. Permet de compter le nombre de vélo en stock d'un certain type
- `nbBikes()` : mutex utilisé pour protégé la variable de stockage des vélos. Permet d'obtenir le nombre de vélo totaux dans le site
- `ending()` : sert à libéré toutes les personnes en attentes de récupérer un vélo ou d'en déposer un

### `Van.h/.cpp`

Permet de gérer le cycle de vie du van et les différentes opérations qu'il doit réaliser (comme équilibrer le nombre de vélos sur les sites par exemple)

#### Attributs

Pas d'attributs autres que les attributs initiaux ont été ajoutés pour cette classe.

#### Méthodes

Pas de méthodes supplémentaires ont été ajoutées cependant voyons quelques particularités d'implémentations:

##### Arrêt du van dans `void Van::run()`

Pour que le van s'arrête en terminant son trajet en cours mais sans effectuer toute sa ronde de service il faut vérifier la condition d'arrêt `PcoThread::thisThread()->stopRequested()` avant chaque déplacement. C'est pour cela que la vérification de cette condition est faite à plusieurs reprises dans la boucle de la méthode `run()`.

##### Équilibrage des sites dans `void Van::balanceSite()`

L'algorithme d'équilibrage est divisé en 2 parties principales:

1. Le cas où le nombre de vélos au site `i` (`V_i`) est plus grand que le nombre de bornes par site - 2.
2. Le cas où le nombre de vélos au site `i` (`V_i`) est plus petit que le nombre de bornes par site - 2.

Et donc selon l'énoncé il ne se passe rien lorsque le nombre de vélos au site `i` est égal au nombre de bornes par site - 2.

Pour être accordé avec l'énoncé, notre code n'effectue donc rien lorsque le nombre de vélos au site `i` est égal au nombre de bornes par site - 2. Cependant, la conséquence de ce choix est que lorsque chaque site a exactement le nombre de bornes par site - 2 vélos, le van ne fait plus rien. Et donc les personnes en attente d'un certain type de vélo peuvent rester bloquées indéfiniment si le site où elles se trouvent n'a pas le type de vélo qu'elles souhaitent. Ce qui finit par bloquer toute la simulation au bout d'un certain temps.

Lors de l'équilibrage, une fois que le bon nombre de chaque type de vélo a été déposé dans le site `i`, on complète avec un type de vélo "aléatoire". Pour ce faire on prend simplement le dernier vélo dans le `vector cargo` ce qui revient au même que de prendre un vélo "aléatoire" puisque les vélos dans le `vector cargo` n'ont pas d'ordre particulier.

### `Person.h/.cpp`

#### Attributs

Aucun attribut supplémentaire n'a été ajouté à cette classe.

#### Méthodes

Pas de méthodes supplémentaires ont été ajoutées cependant voyons quelques particularités d'implémentations:

##### Arrêt des personnes dans `void Person::run()`

Idem que pour le van, pour que les personnes s'arrêtent en terminant leur action en cours mais sans effectuer toute leur boucle de vie il faut vérifier la condition d'arrêt `PcoThread::thisThread()->stopRequested()` avant chaque action. C'est pour cela que la vérification de cette condition est faite à plusieurs reprises dans la boucle de la méthode `run()`.

### `Arrêt de la simulation dans le main.cpp`

Nous avons une fonction `stopSimulation()` qui va être appelée lorsque le bouton "stop simulation" est pressé dans le GUI de l'application. Elle va tout simplement `requestStop()` sur tous les threads utilisé dans la simulation et appelé la méthode `ending()` de chaque bikestation pour les terminer proprement.

## Tests effectués

Les tests sont fait visuellement grâce à l'application.

En notant par D le nombre de vélos au niveau du dépôt et par Vi le nombre de vélos au site i. Le nombre de bornes par site, B ≥ 4.

### Van

En notant par a le nombre de vélos dans la camionnette, elle contiendra toujours le min(2, D).

#### Site avec moins de B - 2 vélos

Le van passant sur un site ayant moins de B - 2 vélos, va déposer le min((B − 2) − Vi
, a) vélos en ne déséquilibrant pas le nombre de type de vélos sur le site. Il pose un type de vélo manquant uniquement s'il l'a avec lui.

#### Site avec plus de B - 2 vélos

Le van va prendre le min(Vi − (B − 2), 4 − a) de vélo sur le site sur lequel il passe et les mettre dans la camionnette.

#### Site avec exactement B - 2 vélos

Le van se balade entre les sites sans prendre ou déposer de vélos.

### Person

#### Comportement de base

Le comportement d'une personne n'a pas de edge case particulier. Pour vérifier le comportement de base d'une personne il suffit donc de vérifier qu'elle:

- Prend un vélo de son site de départ
- Choisi un site aléatoire différent de son site actuel
- Se rend au site choisi à vélo
- Dépose son vélo sur le site
- Choisi un nouveau site aléatoire différent de son site actuel
- S'y rend à pied
- Répète le cycle jusqu'à la fin de la simulation

#### Arret de la personne

Lorsque la simulation doit se terminer, on vérifie que chaque personne termine son action en cours avant de s'arrêter complètement. L'action en cours peut être:

- Déposer un vélo
- Prendre un vélo
- Voyage à pied
- Voyage à vélo

### BikeStation

Il est difficile de tester les différentes fonctionnalités d'une station de vélo de manière isolée. Cependant, nous avons pu vérifier que les vélos étaient bien déposés et pris dans les stations en observant le comportement des personnes dans la simulation globale.

Pour tester `BikeStation` de manière plus isolée, nous aurions pu écrire des tests unitaires pour chaque méthode de la classe. Cependant, cela n'a pas été fait dans le cadre de ce laboratoire par soucis de temps.
