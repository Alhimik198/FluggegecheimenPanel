// SPDX-License-Identifier: GPL-3.0-or-later
#include "Rows.h"

#include <iterator>
#include <utility>

namespace FluggegecheimenPanel
{
    namespace
    {
        enum G : int
        {
            gGeneral, gWhat, gHealth, gPieces, gPlants, gTrees, gRocks, gDents, gElements, gGear, gPhysics, gGame, gProtect
        };

        const Group kGroups[] = {
            { Tab::Main, { "General", "Общее" } },
            { Tab::Main, { "What can break", "Что может ломаться" } },
            { Tab::Main, { "Toughness", "Прочность" } },
            { Tab::Breaking, { "Pieces", "Обломки" } },
            { Tab::Breaking, { "Plants", "Растения" } },
            { Tab::Breaking, { "Trees", "Деревья" } },
            { Tab::Breaking, { "Rocks", "Камни" } },
            { Tab::Breaking, { "Dents and craters", "Вмятины и выемки" } },
            { Tab::Combat, { "Fire, frost, lightning", "Огонь, мороз, молния" } },
            { Tab::Combat, { "Armour and shields", "Броня и щиты" } },
            { Tab::World, { "Physics of the pieces", "Физика обломков" } },
            { Tab::World, { "World and saves", "Мир и сохранения" } },
            { Tab::World, { "Protection", "Защита" } },
        };

        constexpr const char* kOff = "";

        const Row kRows[] = {
            // ---------------------------------------------------------------- Main
            { "bEnabled", gGeneral, false, nullptr, 0, 0, kOff,
              { "Destruction on", "Разрушения включены" },
              { "The main switch. Off: nothing breaks, bends or gets dents any more. Things already broken stay broken.",
                "Главный выключатель. Если снять: ничего больше не ломается и не мнётся. Уже сломанное остаётся сломанным." } },
            { "bGameHitDetection", gGeneral, false, "bEnabled", 0, 0, kOff,
              { "Ordinary hits damage objects", "Обычные удары повреждают предметы" },
              { "Weapons, arrows, spells and shouts damage objects. Off: only other mods and scripts can break things (for example Projectile Wind Physics).",
                "Оружие, стрелы, заклинания и крики повреждают предметы. Если снять: ломать могут только другие моды и скрипты (например, Projectile Wind Physics)." } },
            { "bEnableInExteriors", gGeneral, false, "bEnabled", 0, 0, kOff,
              { "Outdoors", "На улице" },
              { "Objects outdoors can break: forests, roads, towns.", "Предметы под открытым небом могут ломаться: леса, дороги, города." } },
            { "bEnableInInteriors", gGeneral, false, "bEnabled", 0, 0, kOff,
              { "Indoors", "В помещениях" },
              { "Objects inside houses, caves and dungeons can break.", "Предметы в домах, пещерах и подземельях могут ломаться." } },
            { "bPlayerOnly", gGeneral, false, "bEnabled", 0, 0, kOff,
              { "Only the player breaks things", "Ломает только игрок" },
              { "Hits of NPCs, creatures and traps do no damage to objects and gear.", "Удары NPC, существ и ловушек не повреждают предметы и снаряжение." } },
            { "bOneHitBreak", gGeneral, false, "bEnabled", 0, 0, kOff,
              { "Everything breaks from one hit", "Всё ломается с одного удара" },
              { "Ignores the toughness settings below: any hit breaks the object at once. Handy for testing.",
                "Настройки прочности ниже не действуют: любой удар сразу ломает предмет. Удобно для проверки." } },

            { "bDestroyTrees", gWhat, false, "bEnabled", 0, 0, kOff,
              { "Trees", "Деревья" }, { "Trees can be felled. They fall as a whole trunk and lose part of the crown.", "Деревья можно валить: ствол падает целиком и теряет часть кроны." } },
            { "bDestroyBushes", gWhat, false, "bEnabled", 0, 0, kOff,
              { "Bushes and plants", "Кусты и растения" },
              { "Bushes, flowers, ferns and other plants fly apart into boughs and leaves.", "Кусты, цветы, папоротники и другие растения разлетаются на ветки и листья." } },
            { "bDestroyRocks", gWhat, false, "bEnabled", 0, 0, kOff,
              { "Rocks", "Камни" },
              { "Small rocks shatter, pieces chip off big ones.", "Мелкие камни раскалываются, от крупных откалываются куски." } },
            { "bDestroyFurniture", gWhat, false, "bEnabled", 0, 0, kOff,
              { "Furniture", "Мебель" },
              { "Tables, chairs, benches, shelves and doors. Also needed for fences, carts, household things and signs: all of them count as furniture.",
                "Столы, стулья, лавки, полки и двери. Нужна и для заборов, телег, утвари и вывесок: все они считаются мебелью." } },
            { "bDestroyContainers", gWhat, false, "bEnabled", 0, 0, kOff,
              { "Barrels, crates, chests", "Бочки, ящики, сундуки" },
              { "Barrels, crates, chests and other things that hold items.", "Бочки, ящики, сундуки и всё остальное, в чём лежат вещи." } },
            { "bDestroyClutter", gWhat, false, "bEnabled", 0, 0, kOff,
              { "Pottery and small items", "Посуда и мелочи" },
              { "Urns, pots, jugs, bowls and loose small items.", "Урны, горшки, кувшины, миски и мелкие предметы." } },
            { "bDestroyFences", gWhat, false, "bDestroyFurniture", 0, 0, kOff,
              { "Fences and railings", "Заборы и ограды" }, { "Fences and railings in towns, farms and dungeons.", "Заборы и перила в городах, на фермах и в подземельях." } },
            { "bDestroyCarts", gWhat, false, "bDestroyFurniture", 0, 0, kOff,
              { "Carts and boats", "Телеги и лодки" }, { "Carts, wagons, wheelbarrows, boats and sleds.", "Телеги, повозки, тачки, лодки и сани." } },
            { "bDestroyHouseholdProps", gWhat, false, "bDestroyFurniture", 0, 0, kOff,
              { "Household things", "Хозяйственная утварь" },
              { "Sacks, baskets, buckets, weapon racks, wardrobes, hay, firewood, training dummies.", "Мешки, корзины, вёдра, стойки для оружия, шкафы, сено, дрова, манекены." } },
            { "bDestroyLightsAndSigns", gWhat, false, "bDestroyFurniture", 0, 0, kOff,
              { "Lanterns, braziers, signs", "Фонари, жаровни, вывески" },
              { "The light itself may keep shining after the lantern is gone.", "Сам свет может остаться и после разрушения фонаря." } },
            { "bDestroyNatureDebris", gWhat, false, "bEnabled", 0, 0, kOff,
              { "Logs, stumps, mushrooms, bones, ice", "Брёвна, пни, грибы, кости, лёд" },
              { "Fallen logs, stumps, mushrooms, cobwebs, bones, icicles, crystals, gravestones. Each also needs its own kind above: logs need Furniture, mushrooms need Bushes, bones need Pottery, ice needs Rocks.",
                "Поваленные стволы, пни, грибы, паутина, кости, сосульки, кристаллы, надгробия. Нужен и свой вид выше: брёвнам — мебель, грибам — кусты, костям — посуда, льду — камни." } },
            { "bDestroyDungeonProps", gWhat, false, "bDestroyGenericStatics", 0, 0, kOff,
              { "Pipes, grates, coffins", "Трубы, решётки, гробы" },
              { "Dwemer pipes, grates, coffins and barricades in dungeons.", "Двемерские трубы, решётки, гробы и баррикады в подземельях." } },
            { "bDestroyGenericStatics", gWhat, false, "bEnabled", 0, 0, kOff,
              { "Everything else", "Всё остальное" },
              { "Objects that fit no other kind. Switch it off if something odd breaks.", "Предметы, не попавшие ни в один вид. Выключите, если ломается что-то лишнее." } },

            { "fHealthMultiplier", gHealth, false, "bEnabled", 0.1f, 10, "x%.2f",
              { "Toughness of everything", "Прочность всего" },
              { "Multiplies the health of all kinds below: 2 = twice as many hits, 0.5 = half. The quickest way to make the world tougher or weaker.",
                "Умножает здоровье всех видов ниже: 2 — вдвое больше ударов, 0.5 — вдвое меньше. Самый быстрый способ сделать мир крепче или слабее." } },
            { "fTreeHP", gHealth, false, "bDestroyTrees", 1, 1000, "%.0f",
              { "Tree health", "Здоровье деревьев" },
              { "Damage needed to fell a tree. An arrow does about 45-55, an iron sword about 10.", "Сколько урона нужно, чтобы свалить дерево. Стрела наносит примерно 45-55, железный меч около 10." } },
            { "fBushHP", gHealth, false, "bDestroyBushes", 1, 1000, "%.0f",
              { "Bush health", "Здоровье кустов" }, { "Damage needed to break a bush or plant.", "Сколько урона нужно, чтобы сломать куст или растение." } },
            { "fRockChipHP", gHealth, false, "bDestroyRocks", 1, 1000, "%.0f",
              { "Rock health", "Здоровье камня" },
              { "Damage that breaks a small rock or knocks one more chip off a big one.", "Урон, который раскалывает мелкий камень или откалывает очередной кусок от крупного." } },
            { "fFurnitureHP", gHealth, false, "bDestroyFurniture", 1, 1000, "%.0f",
              { "Furniture health", "Здоровье мебели" },
              { "Also for fences, carts, household things, lanterns and signs.", "Действует и на заборы, телеги, утварь, фонари и вывески." } },
            { "fContainerHP", gHealth, false, "bDestroyContainers", 1, 1000, "%.0f",
              { "Barrel and chest health", "Здоровье бочек и сундуков" }, { "Damage needed to break a barrel, crate or chest.", "Сколько урона нужно, чтобы сломать бочку, ящик или сундук." } },
            { "fPotteryHP", gHealth, false, "bDestroyClutter", 1, 1000, "%.0f",
              { "Pottery health", "Здоровье посуды" }, { "Also for bones and skulls. By default one light hit is enough.", "Действует и на кости с черепами. По умолчанию хватает одного слабого удара." } },
            { "fGenericHP", gHealth, false, "bEnabled", 1, 1000, "%.0f",
              { "Health of everything else", "Здоровье всего остального" }, { "For objects that fit no other kind.", "Для предметов, не попавших ни в один вид." } },

            // ---------------------------------------------------------------- Breaking
            { "iMinShards", gPieces, false, "bEnabled", 2, 32, "%.0f",
              { "Fewest pieces", "Меньше всего кусков" },
              { "An object breaks into a random number of pieces, at least this many. Trees and plants follow their own rules.",
                "Предмет распадается на случайное число кусков, не меньше этого. У деревьев и растений свои правила." } },
            { "iMaxShards", gPieces, false, "bEnabled", 2, 32, "%.0f",
              { "Most pieces", "Больше всего кусков" }, { "Upper end of the same range. More pieces look better and cost more performance.", "Верхняя граница того же числа. Чем больше кусков, тем красивее и тем выше нагрузка." } },
            { "iMaxShardsPerBreak", gPieces, true, "bEnabled", 2, 32, "%.0f",
              { "Limit for one break", "Предел на одно разрушение" }, { "One break never creates more pieces than this, whatever the other settings say.", "Одно разрушение никогда не создаёт больше кусков, чем здесь, что бы ни стояло в других настройках." } },
            { "bRecursiveShardBreaking", gPieces, false, "bEnabled", 0, 0, kOff,
              { "Pieces can be broken again", "Куски можно ломать дальше" }, { "Hits split debris and felled trunks into smaller pieces.", "Удары дробят обломки и поваленные стволы на более мелкие куски." } },
            { "iMaxRecursionDepth", gPieces, true, "bRecursiveShardBreaking", 0, 4, "%.0f",
              { "How many times", "Сколько раз" }, { "How many times in a row a piece can be split: piece, piece of a piece...", "Сколько раз подряд можно раздробить кусок: кусок, кусок куска..." } },
            { "iSubBreakShards", gPieces, true, "bRecursiveShardBreaking", 2, 6, "%.0f",
              { "Parts of a split piece", "На сколько частей дробится кусок" }, { "Into how many parts a hit piece or trunk splits. Trunks give four at most.", "На сколько частей распадается кусок или ствол от удара. Стволы — не больше четырёх." } },
            { "fCutJitter", gPieces, true, "bEnabled", 0, 0.35f, "%.3f",
              { "Roughness of the breaks", "Неровность изломов" }, { "0 = straight cuts like with a laser, more = slanted, uneven breaks.", "0 — ровные срезы, как лазером, больше — косые, неровные изломы." } },
            { "fCapUVScale", gPieces, true, "bEnabled", 0.001f, 0.15f, "%.3f",
              { "Texture size on the breaks", "Размер текстуры на изломах" }, { "How finely the texture repeats on fresh break faces. Change it if they look stretched or too grainy.", "Как мелко повторяется текстура на свежих изломах. Меняйте, если она растянута или слишком мелкая." } },
            { "iMaxShardTriangles", gPieces, true, "bEnabled", 250, 20000, "%.0f",
              { "Detail of one piece", "Детальность одного куска" }, { "Most triangles one piece may have. Lower helps weak PCs, but very detailed objects may lose parts.", "Наибольшее число полигонов у куска. Меньше — легче слабому ПК, но очень детальные предметы могут потерять части." } },

            { "bBranchBreak", gPlants, false, "bEnabled", 0, 0, kOff,
              { "Break along real branches", "Ломать по настоящим веткам" }, { "Bushes fly apart as boughs and leaf clusters, a felled tree sheds part of its crown. Off: plants are cut into plain pieces.", "Кусты разлетаются ветками и пучками листвы, поваленное дерево теряет часть кроны. Если снять: растения режутся на обычные куски." } },
            { "bSingleBranchOnHit", gPlants, false, "bEnabled", 0, 0, kOff,
              { "Hits knock off one branch at a time", "Удары сбивают по одной ветке" }, { "Each hit on a tree or bush takes off the branch it lands on. The hit that uses up its health still breaks the whole plant.", "Каждый удар по дереву или кусту сбивает ветку, в которую попал. Удар, отнявший последнее здоровье, ломает растение целиком." } },
            { "fPlantMinHeight", gPlants, false, "bDestroyBushes", 0, 300, "%.0f",
              { "Lowest plant that breaks", "Самое низкое ломаемое растение" }, { "Plants lower than this (game units, a person is about 128) do not break. 0 = all plants break, even grass-like ones.", "Растения ниже этой высоты (игровые единицы, человек около 128) не ломаются. 0 — ломаются все, даже похожие на траву." } },
            { "iMaxBranchPieces", gPlants, true, "bBranchBreak", 1, 48, "%.0f",
              { "Most branches from one plant", "Больше всего веток с растения" }, { "Into how many boughs one plant may break. Lower is lighter on the PC.", "На сколько веток может разлететься одно растение. Меньше — легче для ПК." } },

            { "bLeaveTreeStump", gTrees, false, "bDestroyTrees", 0, 0, kOff,
              { "Leave a stump", "Оставлять пень" }, { "A stump stays in the ground where the tree was cut.", "На месте срубленного дерева остаётся пень." } },
            { "bChopFallenTrunkIntoLogs", gTrees, false, "bRecursiveShardBreaking", 0, 0, kOff,
              { "Felled trunks can be chopped", "Поваленный ствол можно рубить" }, { "Hits cut a felled trunk into logs.", "Удары разрубают лежащий ствол на брёвна." } },
            { "bDropWoodLoot", gTrees, false, "bDestroyTrees", 0, 0, kOff,
              { "Trees give firewood", "Деревья дают дрова" }, { "Firewood drops when a tree falls and when its trunk is chopped.", "Дрова появляются, когда дерево падает и когда рубят его ствол." } },
            { "iWoodPerTrunk", gTrees, true, "bDropWoodLoot", 0, 20, "%.0f",
              { "Firewood per tree", "Дров с дерева" }, { "How much firewood a felled tree gives.", "Сколько дров даёт поваленное дерево." } },
            { "iWoodPerLog", gTrees, true, "bDropWoodLoot", 0, 10, "%.0f",
              { "Firewood per chop", "Дров за распил" }, { "How much firewood each split of the trunk gives.", "Сколько дров даёт каждый распил ствола." } },
            { "fTrunkToppleForce", gTrees, true, "bDestroyTrees", 45, 540, "%.0f",
              { "Push of the falling tree", "Сила падения дерева" }, { "How hard the trunk is pushed over when cut.", "Насколько сильно ствол толкает при падении." } },
            { "fTreeBranchShare", gTrees, true, "bBranchBreak", 0, 1, "%.2f",
              { "Branches lost in the fall", "Сколько веток теряет при падении" }, { "Share of the crown that comes off a felled tree: 0 = none, 1 = all.", "Какая часть кроны отлетает у поваленного дерева: 0 — нисколько, 1 — вся." } },
            { "bTreeBranchesSink", gTrees, true, "bBranchBreak", 0, 0, kOff,
              { "Broken-off branches sink away", "Отлетевшие ветки уходят под землю" }, { "Branches of a felled tree drop through the ground after a moment, only the trunk stays. Off: they lie around as debris.", "Ветки поваленного дерева вскоре уходят под землю, остаётся только ствол. Если снять: лежат рядом как обломки." } },

            { "bRockFlakes", gRocks, false, "bDestroyRocks", 0, 0, kOff,
              { "Big rocks only chip", "Крупные камни только крошатся" }, { "Pieces fly off a big rock but the rock itself never breaks. Off: big rocks break apart too.", "От крупного камня отлетают куски, но сам он не разрушается. Если снять: крупные камни тоже ломаются." } },
            { "bRockDents", gRocks, false, "bRockFlakes", 0, 0, kOff,
              { "Round craters where chips came off", "Круглые выемки на месте сколов" }, { "The hit leaves a round hollow in the rock. Off: a flat cut.", "Удар оставляет в камне круглое углубление. Если снять: плоский срез." } },
            { "fRockFlakeSize", gRocks, true, "bRockFlakes", 4, 60, "%.0f",
              { "Size of a chip", "Размер скола" }, { "Radius of the patch one hit knocks off a big rock, in game units.", "Радиус участка, который один удар сбивает с крупного камня, в игровых единицах." } },
            { "iRockChipsPerHit", gRocks, true, "bDestroyRocks", 1, 8, "%.0f",
              { "Chips per hit", "Осколков за скол" }, { "How many pieces fly off at a time.", "Сколько осколков отлетает за один раз." } },
            { "fRockFullShatterSize", gRocks, true, "bDestroyRocks", 20, 300, "%.0f",
              { "What counts as a big rock", "Какой камень считать крупным" }, { "Rocks smaller than this (diagonal, game units) shatter completely.", "Камни меньше этого размера (диагональ, игровые единицы) раскалываются целиком." } },
            { "bEnableRockChipping", gRocks, true, "bDestroyRocks", 0, 0, kOff,
              { "Break rocks bit by bit", "Ломать камни по частям" }, { "A rock breaks starting where it was hit and a core remains that can be hit again. Matters when \"Big rocks only chip\" is off.", "Камень ломается с места удара, остаётся ядро, которое можно бить дальше. Важно, если «Крупные камни только крошатся» выключено." } },
            { "fRockChipSizeRatio", gRocks, true, "bEnableRockChipping", 0.10f, 0.45f, "%.2f",
              { "How much breaks off a rock", "Сколько откалывается от камня" }, { "Depth of one break as a share of the rock's size (0.24 = about a quarter). For \"Break rocks bit by bit\".", "Глубина одного откола в долях от размера камня (0.24 — около четверти). Для «Ломать камни по частям»." } },
            { "fRockHealthMultiplier", gRocks, true, "bEnableRockChipping", 0.1f, 10, "x%.2f",
              { "Toughness of the rock core", "Прочность ядра камня" }, { "How tough the remaining core is after a rock broke bit by bit.", "Насколько крепко ядро, оставшееся после откола." } },

            { "bPropDents", gDents, false, "bEnabled", 0, 0, kOff,
              { "Dents in objects", "Вмятины на предметах" }, { "A hit that does not break furniture, a barrel or a fence leaves a dent there. Dents are kept in the save.", "Удар, который не сломал мебель, бочку или забор, оставляет вмятину. Вмятины хранятся в сохранении." } },
            { "bPropDentChips", gDents, false, "bPropDents", 0, 0, kOff,
              { "Chips fly out of the dent", "Из вмятины летят щепки" }, { "Small pieces come off where the dent is made.", "В месте вмятины отлетают мелкие кусочки." } },
            { "fPropDentSize", gDents, false, "bPropDents", 1, 60, "%.0f",
              { "Dent size", "Размер вмятины" }, { "Radius of a dent in game units.", "Радиус вмятины в игровых единицах." } },
            { "iPropDentMax", gDents, true, "bPropDents", 1, 64, "%.0f",
              { "Most dents on one object", "Больше всего вмятин на предмете" }, { "Further hits leave no new dents. Every dent makes the model heavier.", "Дальше удары новых вмятин не оставляют. Каждая вмятина утяжеляет модель." } },
            { "bGroundDents", gDents, false, "bEnabled", 0, 0, kOff,
              { "Craters in the ground", "Выемки в земле" }, { "Hits on open ground leave small hollows. Only the look changes, you do not sink in.", "Удары по земле оставляют небольшие углубления. Меняется только вид, провалиться нельзя." } },
            { "fGroundDentRadius", gDents, true, "bGroundDents", 4, 80, "%.0f",
              { "Crater size", "Размер выемки" }, { "Radius of a hollow in the ground in game units.", "Радиус углубления в земле в игровых единицах." } },
            { "iGroundDentMax", gDents, true, "bGroundDents", 1, 500, "%.0f",
              { "Most craters in one area", "Больше всего выемок на участке" }, { "Limit for a quarter of a map cell.", "Предел на четверть игровой ячейки." } },

            // ---------------------------------------------------------------- Combat
            { "bElementEffects", gElements, false, "bEnabled", 0, 0, kOff,
              { "Elements matter", "Стихии действуют" }, { "Fire burns wood and plants, frost makes objects brittle, lightning splits trees. Off: magic is ordinary damage.", "Огонь жжёт дерево и растения, мороз делает предметы хрупкими, молния раскалывает деревья. Если снять: магия — обычный урон." } },
            { "fBurnSeconds", gElements, false, "bElementEffects", 0, 60, "%.1f s",
              { "Burning time", "Время горения" }, { "How long wood and plants keep burning after a fire hit. 0 = they do not catch fire.", "Сколько секунд дерево и растения горят после огня. 0 — не загораются." } },
            { "fBurnDps", gElements, false, "bElementEffects", 0, 200, "%.0f",
              { "Burning damage per second", "Урон от горения в секунду" }, { "Health a burning object loses each second.", "Сколько здоровья теряет горящий предмет за секунду." } },
            { "fFrostBrittleSeconds", gElements, false, "bElementEffects", 0, 120, "%.0f s",
              { "Brittle after frost for", "Хрупкость после мороза" }, { "How long an object stays brittle after a frost hit.", "Сколько секунд предмет остаётся хрупким после мороза." } },
            { "fFrostBrittleMult", gElements, false, "bElementEffects", 1, 10, "x%.2f",
              { "Damage to brittle objects", "Урон по хрупким предметам" }, { "Ordinary hits on a brittle object do this many times more damage.", "Во столько раз сильнее обычные удары по хрупкому предмету." } },

            { "bGearDamage", gGear, false, "bEnabled", 0, 0, kOff,
              { "Armour and shields get dents", "Броня и щиты мнутся" }, { "Blows dent the piece they land on (blocked ones: the shield). Only the look changes: nothing is taken off or loses armour rating. Off by itself with Procedural Armor Destruction.", "Удары мнут ту вещь, в которую попали (при блоке — щит). Меняется только вид: ничего не снимается и не теряет защиту. С модом Procedural Armor Destruction выключено само." } },
            { "bGameGearDetection", gGear, false, "bGearDamage", 0, 0, kOff,
              { "Ordinary hits wear it out", "Изнашивается от обычных ударов" }, { "Off: only other mods and scripts can wear gear out.", "Если снять: изнашивать снаряжение могут только другие моды и скрипты." } },
            { "bGearDamagePlayer", gGear, false, "bGearDamage", 0, 0, kOff,
              { "Also the player's gear", "И снаряжение игрока" }, { "Off: only the gear of NPCs gets dents.", "Если снять: мнётся только снаряжение NPC." } },
            { "bGearShatter", gGear, false, "bGearDamage", 0, 0, kOff,
              { "Small pieces fly off", "Отлетают кусочки" }, { "Strong blows also knock small pieces off the gear.", "Сильные удары ещё и выбивают из снаряжения небольшие кусочки." } },
            { "fGearDentSize", gGear, false, "bGearDamage", 0.25f, 3, "x%.2f",
              { "Size of the dents", "Размер вмятин" }, { "Higher = wider and deeper dents in armour and shields. Applies to new dents. Plate dents most, leather less, cloth hardly.", "Больше — шире и глубже вмятины в броне и щитах. Действует на новые вмятины. Сильнее всего мнутся латы, кожа меньше, ткань почти не мнётся." } },
            { "fGearDurability", gGear, false, "bGearDamage", 10, 2000, "%.0f",
              { "Durability", "Прочность снаряжения" }, { "Damage light armour takes until it is worn through: that blow leaves an extra dent. Heavy armour and shields last longer, clothes shorter; armour rating adds to it.", "Сколько урона выдержит лёгкая броня, пока не износится: такой удар оставляет лишнюю вмятину. На размер вмятин не влияет. Тяжёлая броня и щиты держатся дольше, одежда меньше; показатель брони прибавляет прочности." } },

            // ---------------------------------------------------------------- World
            { "fShardLifetimeSec", gPhysics, false, "bEnabled", 0, 600, "%.0f s",
              { "Debris stays for", "Сколько лежат обломки" }, { "Seconds until debris disappears. 0 = it stays until you leave the area.", "Через сколько секунд обломки исчезают. 0 — лежат, пока вы не уйдёте из этого места." } },
            { "iMaxActiveShards", gPhysics, false, "bEnabled", 8, 512, "%.0f",
              { "Most pieces in the world", "Больше всего обломков в мире" }, { "When there are more, the oldest disappear. Lower it if the game stutters after big fights.", "Если больше, исчезают самые старые. Уменьшите, если игра подтормаживает после больших боёв." } },
            { "iMaxBreaksPerFrame", gPhysics, true, "bEnabled", 0, 64, "%.0f",
              { "Objects breaking in one frame", "Сколько предметов ломается за один кадр" }, { "When more break at once, the rest follow in the next frames, so that explosions do not freeze the game. 0 = no limit.", "Если сразу ломается больше, остальные ломаются в следующих кадрах, чтобы взрыв не вызывал рывок. 0 — без предела." } },
            { "bDebrisPassThroughPlayer", gPhysics, false, "bEnabled", 0, 0, kOff,
              { "Walk through small debris", "Проходить сквозь мелкие обломки" }, { "Small pieces do not block you. Felled trunks and logs still do.", "Мелкие куски не мешают идти. Поваленные стволы и брёвна мешают по-прежнему." } },
            { "bHitWobbleFeedback", gPhysics, false, "bEnabled", 0, 0, kOff,
              { "Objects shake when hit", "Предметы качаются от удара" }, { "A short shake shows that a hit landed but did not break the object.", "Короткое покачивание показывает, что удар попал, но предмет выдержал." } },
            { "fImpulseMultiplier", gPhysics, true, "bEnabled", 0.1f, 5, "x%.2f",
              { "Push from hits", "Толчок от ударов" }, { "How hard pieces are thrown by weapons and arrows.", "Как сильно куски отбрасывает оружием и стрелами." } },
            { "fExplosionImpulseMultiplier", gPhysics, true, "bEnabled", 0.1f, 8, "x%.2f",
              { "Push from explosions and shouts", "Толчок от взрывов и криков" }, { "How hard pieces are thrown by explosions and shouts.", "Как сильно куски отбрасывает взрывами и криками." } },
            { "fShardMassScale", gPhysics, true, "bEnabled", 0.1f, 10, "x%.2f",
              { "Weight of the pieces", "Вес обломков" }, { "Heavier pieces fly less far and are harder to push.", "Тяжёлые куски летят ближе, их труднее сдвинуть." } },
            { "fShardFriction", gPhysics, true, "bEnabled", 0.05f, 1.5f, "%.2f",
              { "Friction", "Трение" }, { "Low = pieces slide far, high = they stop quickly.", "Мало — куски далеко скользят, много — быстро останавливаются." } },
            { "fShardRestitution", gPhysics, true, "bEnabled", 0, 0.95f, "%.2f",
              { "Bounce", "Прыгучесть" }, { "0 = pieces fall flat, near 1 = they bounce like rubber.", "0 — куски просто падают, ближе к 1 — скачут, как резиновые." } },
            { "fShardSelfCollideDelay", gPhysics, true, "bEnabled", -1, 10, "%.1f s",
              { "Pieces touch each other after", "Куски сталкиваются между собой через" }, { "Seconds until pieces of one object start to touch each other. 0 = never, -1 (any value below 0) = from the start, which may make them jump apart.", "Через сколько секунд куски одного предмета начинают сталкиваться друг с другом. 0 — никогда, -1 (любое число ниже 0) — сразу, но тогда они могут разлетаться рывком." } },

            { "bPlayEffectsAndSounds", gGame, false, "bEnabled", 0, 0, kOff,
              { "Sounds and effects", "Звуки и эффекты" }, { "Sounds and dust when something is hit or breaks.", "Звуки и пыль, когда что-то ударяют или ломают." } },
            { "bDropSupportedItems", gGame, false, "bEnabled", 0, 0, kOff,
              { "Things on a broken object fall", "Вещи с разрушенного предмета падают" }, { "Loose items on a broken table or shelf fall down. Off: they may hang in the air.", "Предметы со сломанного стола или полки падают вниз. Если снять: могут повиснуть в воздухе." } },
            { "bBreakSupportedStatics", gGame, false, "bEnabled", 0, 0, kOff,
              { "Fixed things on it break too", "Закреплённые предметы на нём тоже ломаются" }, { "Breakable things that cannot fall break together with what they stand on.", "Ломаемые предметы, которые не могут упасть, ломаются вместе с тем, на чём стоят." } },
            { "bSupportedObjectsFall", gGame, false, "bEnabled", 0, 0, kOff,
              { "Small things fall down whole", "Мелочи падают целыми" }, { "Fixed plates, pots, books and the like fall from a broken object in one piece. Off: they break with it.", "Закреплённые тарелки, горшки, книги и подобное падают с разрушенного предмета целиком. Если снять: ломаются вместе с ним." } },
            { "iMaxFallenObjects", gGame, true, "bSupportedObjectsFall", 8, 256, "%.0f",
              { "Most fallen things in the world", "Больше всего упавших вещей в мире" }, { "Limit for the things that fell down whole. When there are more, the oldest disappear.", "Предел для вещей, упавших целиком. Если их больше, исчезают самые старые." } },
            { "fFallenObjectLifetimeSec", gGame, true, "bSupportedObjectsFall", 0, 3600, "%.0f s",
              { "Fallen things stay for", "Сколько лежат упавшие вещи" }, { "Seconds until things that fell down whole disappear. 0 = they stay until you leave the area.", "Через сколько секунд исчезают вещи, упавшие целиком. 0 — лежат, пока вы не уйдёте из этого места." } },
            { "bLightsBreakWithSupport", gGame, false, "bEnabled", 0, 0, kOff,
              { "Torches and candles go with it", "Факелы и свечи пропадают вместе с опорой" }, { "Lights that only the broken object held fall or break, and their flames go out. Off: they stay in the air.", "Светильники, которые держались только на разрушенном предмете, падают или ломаются, а пламя гаснет. Если снять: остаются в воздухе." } },
            { "bSpillContainerContents", gGame, false, "bDestroyContainers", 0, 0, kOff,
              { "Contents of broken containers spill out", "Содержимое высыпается" }, { "Items of a broken barrel or chest fall to the ground. Off: they are gone with it until it is restored.", "Вещи из сломанной бочки или сундука высыпаются на землю. Если снять: пропадают вместе с ней до восстановления." } },
            { "bDropRockLoot", gGame, false, "bDestroyRocks", 0, 0, kOff,
              { "Rocks give ore", "Камни дают руду" }, { "Broken rocks drop a piece of ore.", "Из разбитых камней выпадает кусок руды." } },
            { "bPersistDestroyedAcrossSaves", gGame, false, "bEnabled", 0, 0, kOff,
              { "Remember destruction in saves", "Помнить разрушения в сохранениях" }, { "Off: everything broken or dented is whole again each time you load a game.", "Если снять: при каждой загрузке игры всё сломанное и помятое снова целое." } },
            { "fRespawnDays", gGame, false, "bEnabled", 0, 365, "%.0f d",
              { "Broken objects return after", "Сломанное возвращается через" }, { "Game days until a broken object comes back. 0 = never. Dents and lost branches stay.", "Через сколько игровых дней сломанный предмет появится снова. 0 — никогда. Вмятины и сбитые ветки остаются." } },

            { "bProtectQuestRefs", gProtect, false, nullptr, 0, 0, kOff,
              { "Quest objects and scripts", "Квестовые предметы и скрипты" }, { "Never breaks objects a quest or script depends on. Switching it off can break quests!", "Не ломает предметы, от которых зависят квесты и скрипты. Если снять, можно сломать квест!" } },
            { "bProtectLoadDoors", gProtect, false, nullptr, 0, 0, kOff,
              { "Doors to other areas", "Двери в другие локации" }, { "Never breaks doors that lead to another area. Switching it off can lock you out of places!", "Не ломает двери, ведущие в другую локацию. Если снять, можно потерять проход!" } },
            { "bProtectPersistentRefs", gProtect, false, nullptr, 0, 0, kOff,
              { "Objects linked to others", "Предметы, связанные с другими" }, { "Never breaks permanent objects that other objects are linked to, such as levers and markers.", "Не ломает постоянные объекты, с которыми связаны другие: рычаги, метки и подобное." } },
            { "bProtectDisabledOrOwnedBed", gProtect, false, nullptr, 0, 0, kOff,
              { "Beds and workstations", "Кровати и верстаки" }, { "Never breaks beds, forges, workbenches, alchemy and enchanting tables.", "Не ломает кровати, кузницы, верстаки, столы алхимии и зачарования." } },
            { "fMinObjectExtent", gProtect, true, nullptr, 1, 200, "%.0f",
              { "Smallest object that breaks", "Самый маленький ломаемый предмет" }, { "Objects with a smaller diagonal (game units) do not break.", "Предметы с меньшей диагональю (игровые единицы) не ломаются." } },
            { "fMaxObjectExtent", gProtect, true, nullptr, 100, 6000, "%.0f",
              { "Largest object that breaks", "Самый большой ломаемый предмет" }, { "Larger objects do not break, except trees. Raising it can make parts of buildings and cliffs breakable.", "Предметы крупнее не ломаются, кроме деревьев. Если увеличить, могут начать ломаться части построек и скал." } },
        };

        constexpr std::string_view kOmitted[] = {
            "bProtectNamedUniqueRefs",  // read by the core but has no effect yet
            "bDebugLog",                // on the Panel tab, not in a group
            "iLanguage",                // follows the panel's language
        };
    }

    std::span<const Group>            Groups() { return kGroups; }
    std::span<const Row>              Rows() { return kRows; }
    std::span<const std::string_view> OmittedKeys() { return kOmitted; }

    Text KindText(std::uint32_t kind)
    {
        static const Text k[] = { { "Not breakable", "Неразрушаемое" }, { "Tree", "Дерево" }, { "Bush or plant", "Куст или растение" }, { "Rock", "Камень" },
                                  { "Furniture", "Мебель" }, { "Container", "Ёмкость" }, { "Pottery", "Посуда" }, { "Other", "Прочее" } };
        return kind < std::size(k) ? k[kind] : k[0];
    }

    Text ReasonText(std::string_view r)
    {
        static const std::pair<std::string_view, Text> k[] = {
            { "OK", { "it can break", "может ломаться" } },
            { "Blacklisted", { "it is in your exclusions", "в вашем списке исключений" } },
            { "ModDisabled", { "destruction is switched off", "разрушения выключены" } },
            { "InteriorDisabled", { "breaking indoors is switched off", "разрушения в помещениях выключены" } },
            { "ExteriorDisabled", { "breaking outdoors is switched off", "разрушения на улице выключены" } },
            { "No3D", { "it is not loaded now", "сейчас не загружено" } },
            { "ActorProtected", { "it is a character", "это персонаж" } },
            { "Projectile", { "it is an arrow or a spell", "это стрела или заклинание" } },
            { "LightProtected", { "it is a light source", "это источник света" } },
            { "QuestObject", { "a quest needs it", "нужно для квеста" } },
            { "ScriptedOrLinked", { "a script or quest depends on it", "от него зависит скрипт или квест" } },
            { "LoadDoor", { "the door leads to another area", "дверь ведёт в другую локацию" } },
            { "PersistentScripted", { "other objects are linked to it", "с ним связаны другие объекты" } },
            { "DisabledOrWorkstation", { "it is a bed, a workstation or hidden", "это кровать, верстак или скрытый объект" } },
            { "UniqueRef", { "it is unique", "это уникальный объект" } },
            { "QuestClutter", { "it is a quest item", "это квестовая вещь" } },
            { "CategoryDisabled", { "this kind is switched off on the Main tab", "этот вид выключен на вкладке «Главное»" } },
            { "ProtectedArchitecture", { "it is part of a building", "это часть постройки" } },
            { "ArchitectureMesh", { "it is part of a building or landscape", "это часть постройки или ландшафта" } },
            { "CreatedDuringPlay", { "another mod placed it during the game", "его поставил другой мод во время игры" } },
            { "TooSmall", { "it is too small", "слишком маленькое" } },
            { "TooLarge", { "it is too large", "слишком большое" } },
            { "LockedDoor", { "the door is locked", "дверь заперта" } },
            { "OverrideDisabled", { "it is excluded in the overrides file", "исключено в файле overrides" } },
            { "PlantTooLow", { "the plant is too low", "растение слишком низкое" } },
        };
        for (const auto& [id, text] : k) {
            if (id == r) {
                return text;
            }
        }
        return { nullptr, nullptr };
    }
}
