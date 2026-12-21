# 시나리오 편집기 새 화면: 나노바나나 주문문

첨부: 1~3번은 편집기 화면 캡처 한 장과 원작 화면(성 정보 창 등) 캡처 한 장. 4~5번은 원작 화면 캡처만. 한 번에 하나씩 보낸다. 글자는 게임 코드가 쓰므로 그림에는 넣지 않는다.

## 1. 화면 시안: 영역 모드 (16:9)
```
Image 1 is a screenshot of my map editor for Romance of the Three Kingdoms XIV. Image 2 is the original game UI: use it as the ART STYLE reference (dark brown translucent lacquer panels, very thin pale antique gold double lines, small square knot ornaments at corners, quiet and restrained).

Redesign the editor screen as a clean, beginner friendly game UI mockup, 16:9, 1920x1080. Keep the 3D hex map from image 1 as the full background.

Layout:
- Top center: one horizontal bar with exactly three large mode buttons side by side. Icons from left to right: a general's helmet, a hexagon outline, a mountain. The MIDDLE button is selected (dark red with a thin gold border), the other two are dark.
- Left side: one narrow panel, about 18% of the screen width, not full height. From top to bottom: a title strip, a small castle icon, three round brush-size buttons (1 hex, 7 hexes, 19 hexes), two wide toggle buttons, and a short list of three rows.
- Top right: one small dropdown button.
- Bottom center: one slim single-line hint strip.
- Bottom right: four small buttons in a row.
- Most of the screen stays open map.

On the map: one region of about 40 hexes around a castle is selected. Its outer border is a thick bright ORANGE line that follows the hexagon edges exactly, with a faint orange tint inside. The map outside is slightly darker. Near the border, 7 hexes under the mouse cursor are highlighted in lighter orange, as if the region is being widened.

No readable text anywhere: use short plain blank strips where labels would be. No letters, no numbers, no watermark. No glow, no neon, no glossy 3D buttons, no extra ornaments.
```

## 2. 화면 시안: 무장 모드 (1번 결과를 첨부하고 이어서)
```
Keep exactly the same screen, style, bar, panel position and map. Change only this:
- The LEFT mode button (helmet) is now selected, the middle one is dark.
- No orange region. One castle on the map has a thin gold ring around it.
- The left panel now shows: a title strip, a row of four small number fields, a wide button, and a list of six officer rows, each with a small square portrait and five short blank strips.
No readable text, no letters, no numbers, no watermark.
```

## 3. 화면 시안: 지형 모드 (1번 결과를 첨부하고 이어서)
```
Keep exactly the same screen, style, bar, panel position and map. Change only this:
- The RIGHT mode button (mountain) is now selected, the middle one is dark.
- No orange region. 7 hexes under the mouse cursor have a thin white outline.
- The left panel now shows a palette of terrain swatches, 4 columns by 5 rows, each a small square picture of the ground from above: plain, sand, marsh, forest, dense forest, hill, mountain, high mountain, shallow water, river, deep sea, rocky ground. One swatch has a gold border. Below the palette: three round brush-size buttons.
No readable text, no letters, no numbers, no watermark.
```

## 4. 실제로 쓸 부품: 모드 막대 바탕 (21:9)
```
The attached screenshot is the ART STYLE reference only: the original UI of Romance of the Three Kingdoms XIV.

Draw ONE empty horizontal plate for a three-button mode bar in this UI. Front view, perfectly straight, symmetrical, centered, filling 94% of the image width, length to height about 7:1. Dark brown lacquer, thin pale gold double line border, a small square knot ornament at each of the four corners. Two thin vertical gold lines divide it into three equal empty cells.

Flat 2D game UI, low contrast, low saturation, only dark brown and pale gold. No gems, no dragons, no bevel, no glow, no shadow.
No text, no letters, no icons, no watermark.
Background: completely flat solid magenta #FF00FF.
```

## 5. 실제로 쓸 부품: 아이콘 8개 (2:1)
```
The attached screenshot is the ART STYLE reference only: the original UI of Romance of the Three Kingdoms XIV.

Draw a sheet of EIGHT separate icons in a strict grid, 4 columns by 2 rows, equal size, each centered in its cell with wide empty space around it.
Row 1: an ancient Chinese general's helmet; a single hexagon outline with small arrows pointing outward from its sides; a mountain with two peaks; an open scroll.
Row 2: an ancient Chinese walled castle with a gate tower; a mountain pass gate with a wall on both sides; a small wooden harbor pier with one boat; a small village of two thatched houses.

Every icon: simple flat silhouette with a few inner lines, single pale antique gold color, same line weight, readable at 32 pixels. No frames, no circles behind them, no gradient, no glow, no shadow, no 3D.
No text, no letters, no numbers, no watermark.
Background: completely flat solid magenta #FF00FF.
```

받은 뒤: 1~3번은 배치를 정하는 시안으로만 쓴다. 4~5번은 자홍 배경을 지우고 크기별로 줄여 화면에 넣는다. 팔레트 그림은 지금 편집기의 지형 견본을 쓴다.

## 6. 실제로 쓸 부품: 지형 타일 18개 (2:1, 사용자 2026-12-19 baseid-76)
원작 지도에서 산·숲·강이 보이는 화면 1~2장을 함께 첨부하고 첫 줄에 `Match the painting style and colors of the attached game map screenshots.`를 더한다.
```
Create one sprite sheet image, 1536 x 768 pixels, for the terrain palette of a Three Kingdoms strategy game map editor.

LAYOUT
- A strict grid: 6 columns x 3 rows, 18 tiles in total, each tile exactly 256 x 256 pixels.
- Inside each tile draw one POINTY-TOP regular hexagon (a corner at the top and a corner at the bottom), 208 pixels wide and 240 pixels high, centered in the tile.
- Everything outside the hexagons is one flat solid color: #FF00FF. No gradient, no shadow, no glow on it.
- All 18 hexagons have exactly the same size and position inside their tile.

STYLE
- Painted top-down map terrain, seen from above at a slight angle, like the ground of a historical Chinese strategy game (Romance of the Three Kingdoms style): realistic but hand painted, muted earthy colors, soft light from the upper left.
- Each hexagon is filled edge to edge with its terrain. No border line, no frame, no bevel.
- The tiles will be shown very small (about 40 pixels), so each one must be recognizable at a glance: strong, simple shapes, clear color differences, no tiny detail.
- No text, no letters, no numbers, no icons, no people, no buildings, no flags.

TILES, left to right, top to bottom
Row 1: 1 Plain: short yellow-green grass, open and flat. 2 Road: the same grass with one wide pale dirt road across the middle from left to right. 3 Sand: pale beige desert sand with soft dune ripples. 4 Wetland: green marsh grass with several shallow blue-grey puddles. 5 Poison swamp: dark murky purple-green swamp with bubbles and a faint sickly mist, no plants alive. 6 Forest: round dark green broadleaf tree crowns, dense.
Row 2: 7 Jungle: very dense, deep green tropical canopy with large palm leaves, clearly darker and wilder than the forest. 8 Low hills: gentle green rounded hills. 9 Middle mountains: brown-green mountains with visible ridges. 10 High mountains: tall grey rocky peaks with snow on the tops. 11 Mountain path: brown-green mountains with a narrow pale winding path between them. 12 Steep mountains: jagged dark rocky mountains, sharp and dangerous, no snow, no path.
Row 3: 13 Cliff: a vertical bare rock wall cutting across the tile, with a dark drop below it. 14 Ford: very shallow clear water over visible sand and stones, easy to wade through. 15 River: calm medium blue river water with gentle ripples. 16 Great river: wide, deep, dark blue water, calm and smooth. 17 Rapids: blue water with clear white flow streaks in one direction. 18 Torrent: violent water with heavy white foam and dark rocks.

Keep the same light, the same scale and the same painting style in all 18 tiles so that they read as one set.
```

받은 뒤: 순서 = 평지·가도·모래·습지·독늪·숲 / 밀림·저산·중산·고산·산길·험산 / 절벽·여울·강·대하·급류·격류. 자홍을 지우고 팔레트 크기로 줄여 넣는다.
