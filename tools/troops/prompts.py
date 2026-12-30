"""육지 부대 원화 프롬프트를 한 파일로 만든다(나노바나나에 부대마다 상자 하나를 넣는다).
  uv run --no-project python -X utf8 tools/troops/prompts.py <나갈 파일.md> [묶음 이름의 앞부분: 그 묶음만]"""
import sys
from pathlib import Path

VIEWS = ("Show the SAME {n} six times on one sheet in a clean grid of 3 columns and 2 rows. Top row: front view, left side view, back view. "
         "Bottom row: front three-quarter view, straight top-down view from directly above, high-angle view from the front left looking down at 50 degrees. "
         "Orthographic look, identical design, identical pose and identical scale in all six views, with clear empty space between them.")
STYLE = ("Style: realistic historical strategy game art in the manner of a painted PC war game, {c}, clear readable silhouette from far away. "
         "Even soft studio light, no cast shadow, plain light grey background, bottom right corner left empty. No flag, no text, no labels, no watermark, "
         "no toy look, no chibi, no blocky or low-poly shapes. Wide 16:9 image.")
MAN = "realistic adult proportions (about 7.5 heads tall), face visible"
BARE = "Hands closed as if gripping {w}, but NO weapon drawn."
LEGS = "standing square with all four legs clearly separated"


def cav(first, rider, horse, colors, hold='a long lance'):
    return ('mounted figure', first, f"Rider: {MAN}. {rider} {BARE.format(w=hold)}\nHorse: powerful, anatomically correct, {LEGS}. {horse}", colors)


def group(first, count, body, colors, hold=None):
    return (f'group of {count} soldiers', first, f"Exactly {count} soldiers in every view, standing close together as one compact block, each figure clearly separated from the others. {MAN[0].upper() + MAN[1:]}. {body}" + (' ' + BARE.format(w=hold) if hold else ''), colors)


def solo(first, body, colors, hold=None):
    """한 사람만: 여럿이 겹친 그림은 깎기 어려웠다(2026-12-27)"""
    return ('single soldier', first, f"Exactly ONE soldier in every view, {MAN}, standing upright with feet apart, both arms held slightly away from the body so that arms, legs and torso are clearly separated. {body}" + (' ' + BARE.format(w=hold) if hold else ''), colors)


def cart(first, body, crew, colors):
    return ('war machine with its crew', first, f"{body}\nCrew: {crew} {MAN[0].upper() + MAN[1:]}.", colors)


T = [
 ('한반도 삼국시대', [
  ('가야 철기병', '뿔 장식 투구, 둥근 목가리개, 등에 구불구불한 깃대꽂이', cav(
   'a Gaya iron cavalryman of 5th-century southern Korea. The overall impression is raw polished iron with curling ornaments.',
   'Bright steel-grey riveted plate cuirass made of broad curved iron plates, a very wide round iron neck collar, a helmet with two large curved horn ornaments, a big round-topped wooden shield with iron edge on the left arm, ochre cloth sleeves.',
   'Dun-colored horse with a bare body, a bold iron face mask, a wide iron chest plate, and a thick S-curved iron ornament rising behind the saddle.', 'polished iron, ochre cloth, brown leather')),
  ('고구려 부월수', '큰 도끼를 멘 보병 셋', group(
   'Goguryeo axe guards as painted in 4th-century Korean tomb murals. The overall impression is broad shoulders and huge axes.', 'three',
   'Dark iron lamellar vests over deep red tunics, wide trousers tied at the ankle, dark cloth caps with two upright feathers. Each man rests one very large thick-bladed battle axe on his right shoulder; the axe heads are oversized and clearly visible.', 'dark iron, deep red cloth')),
  ('신라 장창당', '당나라 기병을 막던 긴 창 보병 넷', group(
   'Silla long-spear infantry of the 7th-century war against Tang cavalry. The overall impression is a braced anti-cavalry wall.', 'four',
   'Two men kneel in front, two men stand behind them, all leaning forward with one foot braced. Grey iron lamellar armor over teal-green cloth, plain iron helmets with neck guards and green feathers.', 'grey iron, teal-green cloth', 'very long spears')),
 ]),
 ('고려시대', [
  ('고려 신기군 (별무반 기병)', '비늘 갑옷, 붉은 어깨 천, 둥근 투구', cav(
   'a Goryeo Singigun cavalryman of the 12th-century Byeolmuban army of General Yun Gwan. The overall impression is disciplined and swift.',
   'Knee-length coat of bright steel scale armor with a deep blue cloth lining, a wide red shoulder cape, a round iron helmet with a tall spike and cloth neck flaps, a full quiver and bow case at the hips.',
   'Dark bay horse with a bare body, a red chest strap with a row of brass bells, and a blue saddle cloth.', 'bright steel, deep blue, red')),
  ('고려 항마군', '여진과 싸운 승병 셋', group(
   'Goryeo Hangmagun warrior monks of the 12th-century Byeolmuban army. The overall impression is fearless monks in flying robes.', 'three',
   'Shaved heads, strong faces, long grey robes with a large saffron-orange sash over one shoulder, simple iron chest plates, large wooden prayer beads around the neck, one foot forward in a fighting stance.', 'grey robes, saffron orange, dark wood', 'long iron staffs')),
  ('고려 삼별초', '몽골과 끝까지 싸운 정예, 큰 방패', group(
   'Goryeo Sambyeolcho elite soldiers who resisted the Mongols in the 13th century. The overall impression is a stubborn shield wall.', 'three',
   'Black lacquered scale armor over dark purple coats, iron helmets with wide brims and purple plumes. Each man holds a tall rectangular wooden shield with a painted fierce guardian face, the three shields forming a tight front.', 'black lacquer, dark purple, painted wood', 'swords in the right hand')),
  ('고려 검차', '창날을 빽빽이 꽂은 수레, 거란 기병을 막음', cart(
   'a Goryeo Geomcha blade cart used against Khitan cavalry in the early 11th century. The overall impression is a rolling wall of blades.',
   'Machine: a strong two-wheeled wooden cart with a tall slanted front wall of thick planks. The wall is painted with a large fierce tiger face, and ten broad, thick iron blades stick out forward from it in two rows. Large spoked wheels with iron rims, long push bars at the rear.',
   'exactly three soldiers in every view, pushing the bars from behind with bent bodies. Steel scale armor over blue coats, round iron helmets.', 'weathered wood, painted tiger face, dark iron, blue cloth')),
  ('거란 철기 (고려의 적)', '사람과 말을 모두 감싼 북방 기병', cav(
   'a Khitan Liao heavy cavalryman of the 11th century. The overall impression is a steppe rider wrapped in fur and steel.',
   'Steel lamellar armor with a thick brown fur collar and fur cuffs, a tall pointed helmet with a mail veil covering the neck, a green coat below the armor.',
   'Black horse with long steel lamellar barding edged with fur, and a steel face mask.', 'steel, brown fur, dark green')),
  ('몽골 궁기병 (고려의 적)', '몸을 돌려 활을 당기는 가벼운 기병', cav(
   'a 13th-century Mongol horse archer. The overall impression is light, low and fast, a rider twisting backwards in the saddle.',
   'Layered brown leather armor over a sky-blue deel coat, a fur-trimmed pointed hat-helmet with a red tassel, upper body turned to the left, left arm stretched out, right hand pulled back to the ear, a large round quiver at the hip.',
   'Small sturdy tan steppe horse with a big head, thick dark mane and bare body, simple leather harness, rolled felt blanket behind the saddle.', 'brown leather, sky blue, tan', 'a bow')),
 ]),
 ('조선시대와 임진왜란', [
  ('조선 신기전 화차', '화살 백 발을 한꺼번에 쏘는 수레', cart(
   'a Joseon Hwacha multiple rocket-arrow launcher cart of the 15th and 16th centuries. The overall impression is a big box full of arrows aimed at the sky.',
   'Machine: a two-wheeled wooden cart with large spoked wheels. On top a big thick wooden launcher box tilted upward at 35 degrees, its front face a dense grid of round holes with rocket arrows peeking out, iron straps and rivets, dark red painted side panels, long handles at the rear.',
   'exactly two soldiers in every view, one holding the rear handles, one crouching beside the wheel with a burning fuse. Joseon black felt hats with round brims and red tassels, blue vests over white clothes.', 'warm wood, dark red paint, blue and white cloth')),
  ('조선 대완구', '비격진천뢰를 쏘는 청동 대포', cart(
   'a Joseon Daewangu bronze siege mortar of the Imjin War, which fires large round iron bombs. The overall impression is a huge bronze mouth.',
   'Machine: a very thick, short bronze mortar with a wide bowl-shaped muzzle, raised rings and handles, tilted upward on a heavy four-wheeled low timber carriage. A large round black iron bomb sits in the muzzle, four more bombs are stacked in a wooden tray.',
   'exactly two soldiers in every view, one lifting a round iron bomb with both arms, one holding a burning fuse stick. Joseon black felt hats with round brims, dark blue studded coats.', 'aged bronze, black iron, dark timber, dark blue cloth')),
  ('조선 팽배수', '귀신 얼굴 방패를 든 보병 셋', group(
   'Joseon Paengbaesu shield infantry. The overall impression is a row of glaring monster faces.', 'three',
   'Each man crouches behind a very large round shield painted with a colorful fierce demon face. Iron helmets with a tall spike and red tassel, dark red studded brigandine coats.', 'colorful painted shields, dark red cloth, iron', 'short swords in the right hand')),
  ('조선 갑사 기병', '징 박은 두정갑과 높은 투구', cav(
   'a Joseon Gapsa armored cavalryman of the 1590s. The overall impression is a long brightly colored coat with rows of golden studs.',
   'Long scarlet brigandine coat with evenly spaced round brass studs and dark fur edging, a tall iron helmet with a gold band, a long spike, a red horsehair tassel and studded cloth neck flaps, a bow case at the hip.',
   'Chestnut horse with a bare body, a blue and yellow saddle cloth, a red tassel under the neck and brass harness fittings.', 'scarlet, brass, dark fur, blue')),
  ('조선 승병', '서산대사와 사명대사의 승병 셋', group(
   'Joseon warrior monks of the Imjin War. The overall impression is calm old masters and fierce young monks.', 'three',
   'The middle one is an older master with a long white beard and a wide conical straw hat, the other two have shaved heads. Long ash-grey robes with a large dark red kasaya over one shoulder, leg wraps, straw shoes, large wooden prayer beads.', 'ash grey, dark red, straw', 'long wooden staffs')),
  ('조선 의병', '붉은 옷의 의병장과 농민 셋', group(
   'Joseon righteous army volunteers of the Imjin War. The overall impression is a scarlet-robed leader with ordinary villagers.', 'four',
   'In front a leader in a bright scarlet robe with a wide black horsehair hat, one arm raised to give a signal. Behind him three farmers in rolled-up white clothes with white headbands and straw shoes, one carrying a big round drum on his chest.', 'bright scarlet, white hemp, black hat', 'farm tools')),
  ('일본 조총 부대 (임진왜란)', '삿갓 투구를 쓴 조총병 넷', group(
   'Japanese ashigaru matchlock infantry of the 1590s. The overall impression is a firing line under wide cone hats.', 'four',
   'Two men kneel in front, two men stand behind. Wide black conical iron hats with a gold circle, simple black lacquered chest armor with a plain gold circle, dark blue clothes. Each man aims a thick-barreled matchlock gun straight forward; the guns are slightly oversized and clearly visible.', 'black lacquer, dark blue, gold')),
  ('일본 기마무사 (임진왜란)', '큰 투구 장식과 등에 단 천 주머니', cav(
   'a mounted samurai commander of the 1590s. The overall impression is a huge golden helmet crest and a big round cloak.',
   'Black lacquered armor with red lacing, large square shoulder guards, a black mask covering the lower face, a helmet with an enormous golden crescent crest, and a big red balloon-like horo cloak swelling behind the back.',
   'Black horse with a bare body, red tasseled harness and a golden-lacquered saddle.', 'black lacquer, bright red, gold')),
  ('명 절강병 (임진왜란)', '등나무 방패와 가지 달린 대나무 창', group(
   'Ming Chinese Zhejiang infantry of the 1590s in the mandarin duck formation. The overall impression is round shields under a bushy bamboo branch weapon.', 'four',
   'Two men crouch in front with large round woven rattan shields painted with tiger faces. Two men stand behind, one of them holding a very thick bamboo pole with many leafy side branches. Red coats with short yellow vests, iron helmets with red tassels.', 'red cloth, yellow, rattan, green bamboo')),
  ('여진 철기 (북방)', '털모자 투구와 징 박은 흰 갑옷', cav(
   'a Jurchen armored cavalryman of around 1600. The overall impression is pale armor and thick northern fur.',
   'White studded brigandine coat with wide sky-blue borders, a tall helmet with a long black plume and thick fur neck flaps, a big fur collar, a bow case and quiver at the hips.',
   'Dark grey horse with a thick winter coat, a bare body, blue tassels on the chest strap and a fur saddle blanket.', 'white, sky blue, black fur')),
 ]),
 ('중국 삼국시대', [
  ('조조 호표기', '호랑이 얼굴 투구, 검은 말', cav(
   'an elite Tiger and Leopard cavalryman of Cao Cao. The overall impression is a black predator.',
   'Black iron lamellar armor with a real tiger pelt over the shoulders and back, a helmet shaped like a snarling tiger head, dark purple cloth.',
   'Black horse with short black armor on the neck and chest only, a leopard-skin saddle blanket and a dark iron face mask.', 'black iron, tiger pelt, dark purple')),
  ('공손찬 백마의종', '흰말 흰옷의 활기병', cav(
   'a White Horse Volunteer mounted archer of Gongsun Zan. The overall impression is pure white from head to hoof.',
   'Light silver scale vest over flowing white clothes, a long white scarf streaming backward, a simple silver helmet with a white horsehair plume, left arm stretched forward, right hand pulled back to the ear, a white quiver at the hip.',
   'Slender pure white horse with a bare body, long flowing mane and tail, light silver harness.', 'white, silver, pale blue shadows', 'a bow')),
  ('서량 철기', '사자 투구와 털가죽, 갈색 말', cav(
   'a Xiliang iron cavalryman of Ma Chao from the northwestern frontier. The overall impression is a wild lion of the desert.',
   'Silver lamellar armor with a wide lion-mane fur collar, a helmet shaped like a lion head with a long flowing golden mane, orange cloth, wolf fur at the waist.',
   'Big sandy-golden horse with a bare body, a heavy silver chest plate, a thick fur saddle blanket and leather tassels.', 'silver, golden fur, burnt orange')),
  ('여포군 함진영', '온몸을 갑옷으로 감싼 돌격 보병 셋', group(
   'the Camp Crushers, elite heavy assault infantry of Gao Shun under Lu Bu. The overall impression is a moving steel wedge.', 'three',
   'Wedge formation with one man in front and two behind. Extremely heavy dark steel plates covering the whole body, closed helmets with tall crimson plumes and only the eyes visible, each man pushing a tall iron-bound rectangular shield with a spiked bronze boss.', 'dark steel, crimson, bronze', 'halberds in the right hand')),
  ('촉 원융노병', '제갈량의 연발 쇠뇌', cart(
   'a Shu Han repeating heavy crossbow of Zhuge Liang on a cart. The overall impression is a clever machine that fires ten bolts at once.',
   'Machine: a compact two-wheeled wooden cart with a large bronze-fitted crossbow, thick wide bow arms, a tall wooden magazine box on top, ten thick iron bolts showing side by side at the front, carved cloud patterns, a big crank at the rear.',
   'exactly two soldiers in every view, one turning the crank, one aiming beside the magazine. Dark green coats, brown leather lamellar armor, iron helmets with green tassels.', 'warm wood, bronze, dark green')),
  ('오 해번병', '물가에서 싸우던 붉은 두건 정예 셋', group(
   'Haifan elite marines of Eastern Wu. The overall impression is agile river fighters.', 'three',
   'Light turtle-shell pattern leather armor over bare tanned arms, bright red headscarves with long tails, rolled-up trousers, bare feet, small bells on the belt. Each man holds a hooked iron grapple with a thick coiled rope over his shoulder and a small round shield.', 'bright red, tanned leather, rope')),
  ('남만 등갑병', '기름 먹인 등나무 갑옷 셋', group(
   'Nanman rattan armor warriors from the Romance of the Three Kingdoms. The overall impression is living basketwork.', 'three',
   'Thick glossy woven rattan armor covering the chest, shoulders and thighs, large dome-shaped woven rattan helmets, big oval woven rattan shields, dark tanned skin with blue war paint, bone necklaces, leaf skirts.', 'glossy golden rattan, dark skin, blue paint', 'broad swords in the right hand')),
  ('황건 역사', '노란 두건의 거한과 부적', group(
   'Yellow Turban giants of the rebellion of Zhang Jiao. The overall impression is fanatic strongmen in bright yellow.', 'three',
   'Very muscular, bare-chested big men with bright yellow headscarves and yellow sashes, ragged brown trousers, yellow paper charms tied to arms and chest. The man in the middle carries a huge log on his shoulder.', 'bright yellow, brown rags, bare skin')),
 ]),
 ('삼국시대 지역 병종 (2026-12-27)', [
  ('하북 대극사', '원소군 장합의 큰 창 중장보병', solo(
   "a Great Halberd Guard of Yuan Shao's army from Hebei, northern China, around 200 AD. The overall impression is a rich, proud northern heavy guard.",
   'Gilded bronze scale armor over a deep yellow long coat, very wide layered square shoulder guards, a tall helmet with a high fan of golden pheasant feathers, a broad bronze belt with a lion face, heavy boots.', 'gilded bronze, deep yellow, dark brown', 'a long halberd')),
  ('병주 함진영', '여포군 고순의 돌격 보병', solo(
   'a Camp Crusher, elite heavy assault infantry of Gao Shun under Lu Bu from Bing Province. The overall impression is a walking steel wall.',
   'Extremely heavy dark steel lamellar covering the whole body down to the shins, a closed helmet with a tall crimson plume and a steel face guard showing only the eyes, a tall iron-bound rectangular tower shield with a spiked bronze boss held in front of the left side.', 'dark steel, crimson, bronze', 'a short halberd in the right hand')),
  ('서량 강족 낙타 기병', '사막의 두 혹 낙타', ('mounted figure',
   'a Qiang tribal camel rider allied with Ma Teng of Xiliang, the northwestern desert frontier, around 200 AD. The overall impression is a towering shaggy desert rider.',
   f'Rider: {MAN}. Brown leather lamellar vest over a sheepskin coat with thick white wool edges, long braided hair, a fur hat with a hawk feather, turquoise and bone necklaces. {BARE.format(w="a long lance")}\nCamel: large, anatomically correct two-humped Bactrian camel, {LEGS}, shaggy tan winter hair on neck and humps, a red and blue woven striped saddle carpet with long tassels, a bronze bell under the neck.', 'tan fur, woven red and blue, turquoise')),
  ('촉 원융노병', '제갈량의 연발 쇠뇌 수레', cart(
   'a Shu Han repeating heavy crossbow of Zhuge Liang on a cart. The overall impression is a clever machine that fires ten bolts at once.',
   'Machine: a compact two-wheeled wooden cart with a large bronze-fitted crossbow, thick wide bow arms, a tall wooden magazine box on top, ten thick iron bolts showing side by side at the front, carved cloud patterns, a big crank at the rear.',
   'exactly two soldiers in every view, standing clearly beside the cart, one turning the crank, one aiming beside the magazine. Dark green coats, brown leather lamellar armor, iron helmets with green tassels.', 'warm wood, bronze, dark green')),
  ('촉 백이병', '유비의 친위대, 흰 깃털 장식', solo(
   "a White Feather Guard, Liu Bei's personal elite guard led by Chen Dao. The overall impression is a noble guard under a cloud of white plumes.",
   'Polished steel lamellar armor over a bright green coat, a big mantle of fluffy white yak-tail plumes over both shoulders, a silver helmet with a very large bushy white plume, white leg wraps, a jade belt plate.', 'white plumes, bright green, silver', 'a long spear')),
  ('촉 무당비군', '남중 산악 정예, 독화살', solo(
   'a Wudang Flying Army mountain soldier of Shu Han, recruited from the highland tribes of Nanzhong. The overall impression is a silent mountain hunter.',
   'Dark indigo tribal clothes with fine red and white embroidery bands, blackened iron scale vest, a large round indigo turban with silver ornaments, a short cape of dark green leaves and feathers, a bamboo quiver on the back, bare calves with climbing straps, a small hand crossbow hanging at the hip.', 'indigo, black iron, silver, leaf green', 'a curved short sword')),
  ('오 해번병', '물가의 붉은 두건 정예', solo(
   'a Haifan elite marine of Eastern Wu from the lower Yangtze river. The overall impression is an agile river fighter.',
   'Turtle-shell pattern leather armor over bare tanned arms, a bright red headscarf with two long tails, a thick coil of rope worn across the chest, a row of small bells on the belt, rolled-up trousers, bare feet, a small round turtle-shell shield on the left forearm.', 'bright red, tanned leather, rope', 'a hooked short sword in the right hand')),
  ('남만 등갑병', '기름 먹인 등나무 갑옷', solo(
   'a Nanman rattan armor warrior of King Wutugu from the Romance of the Three Kingdoms. The overall impression is living basketwork.',
   'Thick glossy woven rattan armor covering chest, shoulders and thighs, a large dome-shaped woven rattan helmet, a big oval woven rattan shield on the left arm, dark tanned skin with blue war paint, a bone necklace, a leaf skirt, bare feet.', 'glossy golden rattan, dark skin, blue paint', 'a broad sword in the right hand')),
  ('남만 맹수 부대', '목록대왕의 호랑이와 조련사', ('beast and its handler',
   'a Nanman war beast unit of King Mulu from the Romance of the Three Kingdoms. The overall impression is a giant tiger barely held back.',
   f'Exactly ONE huge tiger and ONE handler in every view, standing side by side with a clear gap between them. Tiger: anatomically correct, larger than life with its shoulder at the height of a man\'s chest, {LEGS}, wearing a spiked bronze collar and a red leather chest harness with bone ornaments, mouth open in a roar.\nHandler: {MAN}, tanned muscular tribal man with a leopard skin over one shoulder, a tall headdress of colorful feathers, a tooth necklace and a horn trumpet at the belt, holding a thick short chain that leads to the collar.', 'orange tiger fur, red leather, bronze, colorful feathers')),
  ('오환 호랑이병', '유성의 북방 호랑이와 모피 조련사', ('beast and its handler',
   'a Wuhuan war tiger unit from Liucheng on the snowy northeastern frontier, around 207 AD. The overall impression is a pale armored winter tiger stalking forward.',
   f'Exactly ONE huge tiger and ONE handler in every view, standing side by side with a clear gap between them. Tiger: anatomically correct Siberian tiger with long thick pale-gold and white winter fur and bold black stripes, larger than life with its shoulder at the height of a man\'s chest, {LEGS}, head low and teeth bared, wearing dark iron lamellar armor over the shoulders and back, an iron forehead plate and a wide collar edged with grey wolf fur.\nHandler: {MAN}, steppe tribesman with a shaved forehead and one long braid, a grey wolf-fur cape, a dark blue felt coat, leather boots with fur tops, a bronze belt with animal plaques, holding a thick short chain that leads to the collar and a coiled whip in the other hand.', 'pale gold and white tiger fur, dark iron, grey wolf fur, dark blue')),
  ('황건 역사', '노란 두건의 거한', solo(
   'a Yellow Turban giant of the rebellion of Zhang Jiao in 184 AD. The overall impression is a fanatic strongman in bright yellow.',
   'A very muscular bare-chested big man with a bright yellow headscarf with long tails, a wide yellow sash, ragged brown trousers, yellow paper charms with simple red strokes tied to arms and chest, large wooden prayer beads, rope wraps on the forearms.', 'bright yellow, brown rags, bare skin', 'a huge wooden club')),
  ('위 벽력거', '관도에서 쓴 조조의 투석 수레', cart(
   "a Thunderbolt Cart, the mobile stone thrower of Cao Cao at the Battle of Guandu in 200 AD. The overall impression is a tall swinging beam above a dark war cart.",
   'Machine: a four-wheeled heavy timber cart with a tall A-shaped frame, one very long throwing beam with a leather sling holding a big round stone at the rear end and a bundle of thick pulling ropes at the front end, iron plates painted with a dark blue thunder pattern, spare stones in a tray.',
   'exactly two soldiers in every view, standing clearly beside the cart and gripping the pulling ropes. Black iron lamellar armor over dark blue coats, round iron helmets with blue tassels.', 'dark timber, black iron, dark blue')),
  ('촉 목우유마', '제갈량의 나무 소 수레', cart(
   'a Wooden Ox, the legendary mechanical transport of Zhuge Liang of Shu Han. The overall impression is a wooden ox that seems to walk by itself.',
   'Machine: a life-sized ox built from carved wooden planks, bronze joints and visible gears, with a carved ox head with curved horns, four jointed wooden legs clearly separated, and grain sacks and arrow bundles strapped high on both sides of its back.',
   'exactly one soldier in every view, walking clearly beside the ox with one hand on a control lever at its neck. Dark green coat, brown leather lamellar armor, iron helmet with a green tassel.', 'warm carved wood, bronze, dark green, linen sacks')),
 ]),
 ('조선 기마 장수 (2026-12-28)', [
  ('조선 장군', '붉은 두정갑, 삼지창 달린 높은 투구, 회백색 말, 칼을 높이 듦', cav(
   'a mounted Joseon Korean general of the Imjin War, 1590s. The overall impression is a proud commander in blazing scarlet armor on a pale horse.',
   'Bright scarlet Korean brigandine coat (dujeong-gap) reaching below the knees, covered with evenly spaced large round brass studs, thick dark brown fur trim along every edge, the wide coat skirts spreading over both sides of the saddle, golden dragon-shaped shoulder ornaments. Oversized tall Korean general helmet: a black lacquered bowl with gold dragon fittings and a small front visor, a high finial ending in a small golden trident, a very full red horsehair tassel hanging from the finial, and scarlet studded neck and ear flaps with fur edges. Short black beard. Right arm raised high and straight up, left hand low in front of the saddle. This is Korean armor: no Japanese samurai armor, no crescent crest, no face mask, no Chinese lamellar, no cloak.',
   'Pale dapple-grey horse with a bare body, dark grey mane and tail, a deep blue saddle cloth with a yellow border, one large round red tassel under the neck, brass harness fittings.', 'bright scarlet, brass gold, dark fur, pale grey horse, deep blue', 'a sword in the raised right hand and the reins in the left hand')),
  ('조선 기마 궁수', '붉은 두정갑, 활을 당긴 자세, 검은 말', cav(
   'a Joseon Korean armored horse archer of the northern frontier cavalry, 1590s. The overall impression is a red rider at full draw on a black horse.',
   'Scarlet Korean brigandine coat with rows of round brass studs, split at the front and back for riding, dark blue sleeves with leather bracers, black leather boots. Rounded iron Korean helmet with a short spike, a red horsehair tassel and scarlet studded neck flaps. A large tiger-skin quiver full of white-feathered arrows at the right hip and a black bow case at the left hip. Upper body turned to the left, left arm stretched straight out, right hand pulled back to the ear. This is Korean armor: no Japanese samurai armor, no Mongol fur hat, no cloak.',
   'Glossy black horse with a bare body, a white blaze on the face and four white lower legs, a yellow saddle cloth with a blue border, a red chest strap with small brass bells.', 'scarlet, brass, dark blue, yellow, black horse', 'a bow')),
  ('홍의장군 (곽재우)', '붉은 철릭과 검은 갓, 흰말', cav(
   'the Red-Robed General Gwak Jae-u, Korean righteous army leader of the Imjin War, 1592. The overall impression is a scarlet flame on a pure white horse.',
   'Brilliant scarlet Korean military robe (cheollik) with very wide sleeves and a long pleated skirt streaming backward in the wind, worn over a short scarlet studded armor vest with brass studs, a wide dark blue sash around the waist. Large black Korean officer hat with a round crown and a wide flat brim, a bunch of long red feathers and peacock feathers on top, a string of amber beads under the chin. Long black beard, calm sharp eyes. Right arm stretched forward to give the signal to charge, left hand low in front of the saddle. Korean clothing only: no Japanese or Chinese armor, no helmet.',
   'Pure white horse with a bare body, a long flowing white mane and tail, a black leather harness, a dark blue saddle cloth with a red border, red tassels on the chest strap.', 'brilliant scarlet, black, pure white horse, dark blue', 'a sword in the outstretched right hand and the reins in the left hand')),
 ]),
 ('이미 받은 네 부대 (다시 뽑고 싶을 때만)', [
  ('고구려 개마무사', '받음', cav(
   'a Goguryeo heavy cataphract from 5th-century Korean tomb murals. The overall impression is a massive dark iron wall.',
   'Dark iron lamellar armor laced with deep red cord, high upright neck guard, long lamellar sleeves and leg guards, conical iron helmet with cheek guards, a tuft of red feathers. No cloak.',
   'Brown horse with dark iron lamellar barding over neck, chest and whole body down to the knees, red cloth hem, iron face mask with a small crest.', 'weathered dark iron, strong red accents')),
  ('백제 금갑 기병', '받음', cav(
   'a 7th-century Baekje noble cavalry captain in golden lacquered armor. The overall impression is light, fast and splendid.',
   'Bright golden-yellow lacquered armor over a white and navy robe, golden helmet with a pair of tall openwork wing ornaments and a long white plume, a very large navy cloak with a gold border spread open by the wind, right arm stretched straight up.',
   'Slender white horse with a bare body, long white mane and tail, gilded face mask, red tassels, navy and gold saddle cloth.', 'bright gold, pure white, deep navy', 'a raised sword')),
  ('신라 노당', '받음', cart(
   'a 7th-century Silla heavy crossbow cart. The overall impression is a massive mounted siege crossbow.',
   'Machine: a four-wheeled wooden war cart with spoked wheels and iron rims, a low front shield board painted dark teal with a round bronze boss, a huge crossbow with dark red lacquered bow arms, a windlass at the rear and one huge bolt loaded.',
   'exactly three soldiers in every view, two at the windlass, one aiming along the stock. Grey iron lamellar armor over teal-green cloth, iron helmets with small green feathers.', 'weathered wood, worn iron, teal')),
  ('남만 코끼리병', '받음', ('elephant', 'a Nanman war elephant of the Three Kingdoms period with a wooden fighting tower.',
   f'Elephant: huge, anatomically correct Asian bull elephant, {LEGS}, long tusks with bronze rings, ears spread slightly outward, red saddle blanket with teal border and yellow zigzag pattern, red forehead cover with a bronze disc.\nTower: a compact open wooden howdah, railings covered in tiger skin, four dark red posts, a small thatched roof with two horn ornaments.\nWarriors: exactly three in every view, one driver on the neck, two in the tower. {MAN[0].upper() + MAN[1:]}. Tanned skin, rattan armor, feather headdresses, NO weapons drawn.', 'earthy colors with red and teal accents')),
 ]),
]


def one(u):
    noun, first, body, colors = u
    return f'Character turnaround sheet for a 3D game model: {first} {VIEWS.format(n=noun)}\n\n{body}\n\n{STYLE.format(c=colors)}'


def main():
    pick = [t for t in T if len(sys.argv) < 3 or t[0].startswith(sys.argv[2])]
    n = sum(len(u) for _, u in pick)
    out = [f'# 육지 부대 원화 프롬프트 모음 ({n}개, 나노바나나)\n',
           '- 부대마다 **새 대화**에서 회색 상자 하나를 통째로 넣는다. 다른 부대의 그림은 붙이지 않는다.\n- 그림 한 장에 여섯 방향이 나온다. 여섯 방향의 모양이 서로 다르면 맨 아래의 말을 이어서 넣는다.\n- 가는 창·칼·활·깃발은 일부러 뺐다. Blender에서 따로 만들어 붙인다. 도끼·총·방패처럼 굵은 것은 그림에 넣었다.\n- 보병은 셋이나 넷을 한 덩어리로 뽑는다. 한 명씩이면 지도에서 작아서 안 보인다.\n']
    i = 0
    for era, units in pick:
        out.append(f'\n# {era}\n')
        for name, hint, (noun, first, body, colors) in units:
            i += 1
            out.append(f'\n## {i}. {name}\n\n{hint}\n\n```\nCharacter turnaround sheet for a 3D game model: {first} {VIEWS.format(n=noun)}\n\n{body}\n\n{STYLE.format(c=colors)}\n```\n')
    out.append('\n# 여섯 방향이 서로 다를 때 이어서 넣는 말\n\n```\nKeep exactly the same design. Make all six views show the identical subject: same number of people, same armor, same colors, same pose, same proportions and same scale, seen only from different angles. Keep the plain light grey background and all legs clearly separated.\n```\n')
    Path(sys.argv[1]).write_text(''.join(out), encoding='utf-8')
    print(n, '개', '부대')


if __name__ == '__main__':
    main()
