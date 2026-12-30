# 여러 부대 이동 목록 재설계와 나노바나나 프롬프트 (2026-12-24, groupmove1224-62)

사용자: 「아래버튼 뭐 아무것도 안보여.. 버튼도 너무 작고」 「눌렀다는 느낌도 없어」 「ui 다시 재설계하면 안돼? 나노바나나에 넣을걸로」

> 이 문서 뒤에 바뀐 것(groupmove1224-64·65, local729): 버튼 바탕과 스크롤은 나노바나나 그림 대신 원작 게임 파일의 그림을 쓴다. 나노바나나 그림이 남은 곳은 테두리, 제목, 무장 줄, 고리, 버튼 아이콘의 모양이다. 원작 그림의 이름과 색은 `docs/UI_ADD_GUIDE.md` 7.6 끝에 있다.

## 새 배치 (폭 376, 1080줄 기준, 위에서부터)

| 자리 | 높이 | 내용 |
|---|---|---|
| 제목 | 54 | 여러 부대 이동 n/m |
| 안내 줄 | 34 | 지금 할 일. 목록 맨 아래에서 제목 밑으로 옮김 |
| 무장 줄 | 81 x 7 | 지금과 같은 모양. 8줄에서 7줄로, 나머지는 스크롤 |
| 큰 버튼 2개 | 104 | 나란히. 폭 184씩, 위에 아이콘, 아래에 큰 글씨 |

합 759 (한계 808). 버튼 상태 넷: 보통, 켜짐(밝은 금빛), 누름(안으로 들어감), 쓸 수 없음(어두움). 글씨는 게임 글씨체로 DLL이 그리므로 그림에는 글자가 없어야 한다.

## 프롬프트 1: 전체 모습 (지금 화면 사진을 함께 넣음)

```text
Redesign the attached game UI panel. It is a vertical army list for a Three Kingdoms strategy game (Koei "Romance of the Three Kingdoms XIV" look).
Keep the overall style of the attached panel: dark lacquered wood, thin muted antique-gold lines, simple Chinese fretwork corners, dark navy rows with a wide portrait on the left, a round formation emblem in the middle and text on the right.

New layout, from top to bottom:
1. Title bar.
2. A slim guide line directly under the title.
3. Seven officer rows, same design as in the attached picture, with a slim scroll bar on the right.
4. At the bottom, two LARGE buttons side by side, each about half the panel width and clearly taller than one officer row. Each has a big simple icon on top and a big label below.
   Left button: icon of several hexagons in formation with an upward arrow. Label: "대열 그대로 진군". Show this one switched ON: glowing warm gold face, bright border.
   Right button: icon of a circular return arrow. Label: "모두 명령 취소". Show this one in its normal state.

The two buttons must be the easiest thing to notice after the portraits. They must look like thick physical bronze-and-wood buttons that can be pressed: raised bevel, light top edge, shadow under the bottom edge. They must not look like the title bar or a text line.
Muted, historical, matte colors. No neon, no glossy mobile-game look, no plastic, no large ornaments, no dragons.
Portrait orientation, flat front view, whole panel visible, plain dark grey background.
```

## 프롬프트 2: 잘라 쓸 부품 (프롬프트 1의 결과 그림을 함께 넣음)

```text
Using exactly the style of the two large buttons in the attached picture, make a sprite sheet of button parts for a game.
Canvas 2000 x 1500, background pure flat green #00FF00 everywhere, no gradient and no shadow on the green.

Four empty button plates in a 2 x 2 grid, all exactly the same size and shape, 736 x 416 pixels each, straight front view, at least 60 pixels of green between them:
- Top left: NORMAL. Dark wood face, antique-gold border, raised bevel, light top edge.
- Top right: ON. Same plate, warm glowing gold face, bright border.
- Bottom left: PRESSED. Same plate pushed in: darker face, inner shadow along the top edge, no raised bevel.
- Bottom right: DISABLED. Same plate, flat, desaturated and dim.

Below them, in one row, two separate icons, each about 260 x 260 pixels, solid light ivory color with a thin dark outline, simple bold shapes that stay readable at 40 pixels:
- Seven hexagons in a tight formation with one upward arrow.
- One circular return arrow.

Leave the bottom right corner of the canvas empty green.
The plates must be completely empty: no letters, no numbers, no symbols, no icons on them. No text anywhere in the picture. No green inside the parts. Nothing overlaps or touches.
```

받은 그림: 프롬프트 1 = `tools/group_board_art/frame.webp`(테두리·제목·안쪽 바탕을 잘라 씀), 프롬프트 2 = `parts3.webp`(버튼 넷, 아이콘 둘). `tools/gen_group_board_art.py`가 `src/group_board_art.h`로 만든다. 무장 줄·스크롤·초상화 테는 전의 `parts2.webp`·`parts.webp` 그대로.
실제 값: 테두리 폭 429, 제목 53, 안내 32, 줄 81 x 7, 버튼 구역 100(버튼 198 x 92), 아래 테두리 23, 합 775.
누른 느낌: 누르는 동안 「누름」 그림과 2px 내려앉기, 뗀 뒤 짧게 밝아짐.
