# 영웅 그림 제작 기록

게임 안에서 쓰는 원본 그림 네 장을 Codex 내장 이미지 생성 도구(`image_gen`)로 만들었다. `Resources/Realm/Heroes/`에서 파일을 읽고 게임이 칸의 좌표를 지정해 그린다. 기존 레온과 세린, 탐험 장비는 게임에 있던 그림을 그대로 표시한다.

## 새 인물 16명

`Resources/Realm/Heroes/Champions.png`

```text
Use case: stylized-concept
Asset type: One square 4 by 4 portrait sprite atlas texture for an original fantasy strategy game's circular commander portraits.
Primary request: A precise production 4-column x 4-row grid, exactly SIXTEEN equally sized square paintings, edge to edge with no gaps or gutters, no boxes drawn. Absolutely uniform grid. Each individual cell is a finished close-up fantasy portrait of one different original adult hero, head and pauldrons, expressive eyes, visible silhouette, 3/4 view. Center the entire face within the central 60% of each cell for a circular crop, eyes halfway down each cell. The individual square backgrounds extend fully to cell edges. Use dark jewel-toned painterly environments specific to each hero.
Style: lush, confident realistic hand-painted 1990s high-fantasy PC strategy game portraits. Heroic, vibrant, old-master light on the cheekbones, rich textured brushwork with crisp small-scale details, warm face highlights, contrasting cold rim light and deep shadows, bold simple silhouettes extremely legible at 64 pixels. Visible differences in face shape, age, disposition, species and clothing. No photorealism, no anime, no UI.
Precisely ordered characters from left to right, top to bottom:
Row 1: Korean woman ranger with short black windblown bob, emerald hood pushed back and a single hawk feather; stocky grizzled dwarf smith with a huge orange braided beard, bronze circlet against forge sparks; Korean spirit caller woman with long dark hair, small crimson tassels and golden bells in a red hair ornament and an intense gaze against violet mist; smiling mature brown-skinned desert caravan prince with a black curly beard and rich saffron turban.
Row 2: fearless dark-skinned female ship captain, copper braids and navy coat with gold rope against a sea; an ancient tree-man with mossy crown, bark face, glowing amber eyes; older black woman paladin with short silver curls in ivory and gold plate against dawn; a sentient jackal-headed commander, angular black canine face and gold Egyptian lapis-inlaid armor.
Row 3: pale oracle adult woman with white hair and indigo blindfold, luminous small gold halo behind her; a heroic anthropomorphic male mountain ram knight with massive curled horns and iron armor; redhead woman alchemist, brass goggles on her forehead, wry smile, orange light; a solemn male moon elf with long silver-blue hair and pointed ears, sapphire robes and crescent moon on his brow.
Row 4: anthropomorphic emerald crocodile beast keeper, reptile face with strong jaw, jade beads and bone necklace; older rugged Nordic white-haired woman with an ice-blue braid and fur cloak in a snowstorm; sentient clockwork knight with elegant bronze mask and bright cyan eyes, gears and an azure flame behind; a dusk-purple dark elf woman rogue with raven hair, violet head scarf and sharp amber eyes.
Constraints: image is square. Treat it as one seamless 4x4 equal-sized contact sheet of separate portrait tiles with centers at x=12.5%,37.5%,62.5%,87.5% and y=12.5%,37.5%,62.5%,87.5%. No text, no numbering or letters, no lines, no borders, no logos, no figures crossing cell boundaries, no visible hands, no weapons obscuring faces, no existing characters.
```

## 무기와 갑옷 등 16종

`Resources/Realm/Heroes/Armory.png`

```text
Use case: stylized-concept
Asset type: One square 4 by 4 inventory icon sprite atlas texture for a polished, original dark fantasy PC strategy game.
Design an exact 4-column 4-row grid of SIXTEEN square inventory item illustrations. No borders, frames, gutters, separators, letters, labels, numbers or text. All cells have the same flat, very dark indigo midnight blue matte background (#101b2a), extremely subtle soft ambient shadow beneath each isolated object. Every tile has one centered, detailed, complete, beautiful painted object with generous dark space around. Large bold shapes clearly legible at 64 px. Each object must remain inside its cell, with 14 percent empty margins on all sides. Jewel-like luminous accents, exquisite finely detailed hand-painted high-fantasy item icons, three-quarter views, vivid contrasting materials, prominent warm edges, crafted for a premium strategy video game. Use one consistent key light from above left. Precise ordering left to right, top to bottom:
Row 1 weapons: a diagonal bronze longsword with a yellow sun disc hilt and glowing warm blade; an elegant green recurve bow with a single bright white feather; a violet bone wand with tiny red bells and a luminous purple flame; a heavy rectangular war hammer made from dark iron with bright red cracks of volcanic lava.
Row 2 armor: a blue-steel kite shield emblazoned with a simple gold tower; an amber fur cloak fastened with a white wolf fang; an ornate white and gold paladin chestplate with a red enamel gem; a coiled emerald sea-serpent scale breastplate with silver filigree.
Row 3 small magic relics: a glowing crescent moon pendant of cyan crystal on a silver chain; a tiny black skull incense censer emitting a curl of violet smoke; a round gold pocket watch filled with spinning gears and teal sand; a brass telescope with a dark brown grip and blue glass lens.
Row 4 field equipment: one pair of dark green leather travel boots with cream feather wings; a bundled coil of saffron climbing rope with a steel grapnel; a little lavender vial of healing salve sealed with a white bandage bearing a golden sun; a scarlet leather coin pouch overflowing with gold coins.
Correct geometry is vital, equally sized square cells, positions at x=12.5%,37.5%,62.5%,87.5% and y=12.5%,37.5%,62.5%,87.5%. One sprite atlas, no figures, no UI or tiny objects in the backgrounds.
```

## 투구와 신발 등 8종

`Resources/Realm/Heroes/Headwear.png`

```text
Use case: stylized-concept
Asset type: A single wide 2:1 sprite atlas texture of armor and boots for a polished fantasy strategy game, matching exquisitely painted classical European fantasy inventory objects.
Primary request: create an exact FOUR-column by TWO-row grid of EIGHT equally sized SQUARE cell illustrations, edge to edge. Landscape 2:1 canvas. No gutters, no drawn frames, no separator lines, no UI or letters, no lettering, no numbers or logos. Each object is centered in its own cell, fits fully, with a 12 percent margin of dark empty space around it. Uniform flat solid deep dark midnight indigo-blue (#101b2a) across the entire backdrop. Exquisite hand-painted realistic video game icons with vivid reflected light, saturated jewel accents, deep shadows, confident sharp edges, tactile materials and bold readable outlines. Each different item is clearly legible at 64 pixels. No characters wearing the helmets, all objects are empty.
Top row, left to right: 1 a single gleaming steel closed knight's helm with a short extravagant crimson plume and tiny crimson jewel. 2 a single gold and black owl mask helm, enchanted turquoise glowing eyes and two sweeping feather brows. 3 a single richly embroidered wine-red ritual hood draped over an empty dark silhouette with small gold bells hanging from it, absolutely no face. 4 an ornate gold mechanical crown with tiny exposed gears and a luminous emerald gem.
Bottom row, left to right: 1 a pair of heavy steel plate sabatons with red straps and brass rivets. 2 a pair of sea-blue weathered leather sailor boots with white wave embroidery and curled tops. 3 a pair of stealthy dusky purple cloth boots with a short curved silver spike on each toe. 4 an elegant black chain mail shirt torso with short sleeves, a turquoise leather belt and steel collar.
Maintain uniform visual scale. A two-row four-column sprite sheet. Place the individual silhouettes at x=12.5%,37.5%,62.5%,87.5% with y=25% and 75% respectively. Do not add anything outside these eight cells.
```

## 성장 특성 12종

`Resources/Realm/Heroes/Talents.png`

```text
Draw ONE perfectly registered 4:3 landscape 2D strategy game atlas with exactly 12 illustrative icons, 4 equal columns across and 3 equal rows down. Every invisible cell must be square and occupy one twelfth of the canvas. This is a production sprite sheet, so the icon centers must be at X=12.5%, 37.5%, 62.5%, 87.5% and Y=16.67%, 50%, 83.33%. Flat solid very dark midnight navy #0b1421 throughout, absolutely no lines, grid, frames, badges, text, letters, numbers, captions, or logos. Each individual icon must be completely within its own cell at 76% height or width, with at least 10% breathing space on every edge for game cropping. Make twelve distinct, expressive, hand-painted high fantasy talent illustrations readable even at 48px. Clear large silhouettes, deft painted brush edges, restrained polished antique gold accents, teal rim lighting, jewel tones, warm amber highlights and cool cobalt shadows. A storybook aesthetic for an original military expedition game.
Row 1, left to right: a turquoise and gold fork-tailed regimental standard tilted on a short pole; a single large cyan and gold stained glass eagle's eye above two little mountain peaks; a brown leather horse saddle with a metal stirrup; two overlapping carved round steel shields with sapphire bosses.
Row 2, left to right: one blazing white feathered arrow tracing a gold crescent upwards; two hands in different colored armor clasped in alliance; a golden crescent moon hanging over a small blue watchtower with a lit window; a closed campaign field manual bound in red leather embossed with a breached stone gate.
Row 3, left to right: a rolled ivory field bandage with two green leaves and a small flask; a red barrel marching drum with two mallets; an open blue spellbook with a single luminous silver moon floating above it; a slightly curled aged bounty contract held shut with red sealing wax and two gold coins.
Do not add visual elements beyond the described icons, no connections between tiles or backgrounds. Maintain the exact 4 x 3 spacing.
```
