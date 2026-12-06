# 003 · Number magic on the boardwalk

**Owner requirement:** Combining and splitting Numberblocks is essential to the game. **Proposed encounter:** Light the boardwalk. The encounter, controls, and art treatment are awaiting owner and cloud design review.

[Try the interactive storyboard](play.html) by opening the HTML file locally. It runs offline. The study uses schematic characters so you can judge the actions and timing separately from character art.

![Proposed boardwalk encounter, from three Ones to Three and back to Two and One](storyboard.png)

All four frames are staged design studies. The review set rebuilds the preliminary bodies with equal-sized units and repositions the features. The owner rejected the old world aesthetic. This packet preserves the arithmetic interaction for the Unreal redesign.

## What the player does

The boardwalk's upper lantern is dark. Three Ones are nearby, each too short to reach it. Join two of them to make Two. The spare One stays beside Two where the player can still count her. Join them to become Three and reach the lantern. Now the boardwalk needs two lights operated at once: split Three into Two and One so each can take a different place. The player can split Two again or recombine the friends and try a different order. Across the whole encounter there are exactly three unit blocks.

The proposal gives the player two different reasons to transform: height changes what one character can reach, while splitting changes how many places the friends can occupy. Later encounters can repurpose the same ability. For example, Five could split into Four and One to reach a tall fixture or into Three and Two to work across two shorter stations. Cloud owns the progression and architecture decisions.

## Source and critique

The animation review now has timed observations of two additions and two splits, including how the upper cell travels, how faces change and when the old and new numberlings appear. [Frame-by-frame episode observations](episode-motion.md)

In *Another One*, One's wish for a tennis partner sets up two Ones joining to become Two. *The Whole of Me* explores characters as wholes made of parts. In the proposed encounter, let a situation the player cares about motivate the maths, then allow time to see what the characters have become. The boardwalk and lanterns are original to this proposal. [Official episode: Another One](https://www.blocksuniverse.tv/numberblocks-episodes/another-one) · [Official episode: The Whole of Me](https://www.blocksuniverse.tv/numberblocks-episodes/the-whole-of-me) · [NCETM Series 1 teaching notes](https://www.ncetm.org.uk/classroom-resources/ey-numberblocks-series-1/)

In the current game, `lore_coast/scripts/actors.gd` divides a fixed torso height by the block count. Two and Three therefore gain seams without gaining height. The proposed reach puzzle only reads if one block occupies a consistent amount of space across the cast. Keep the spare One visible as the first pair joins. Hold on Three's reach and on the two separated friends long enough for the player to see why each transformation mattered.

For the next art review, cloud should specify the contact pose, face and numberling transition, sound cue, and two characters' reactions on splitting. Local should return a continuous in-engine shot with the sound muted as well as a version with sound. Review whether a player can follow the blocks and predict what will happen without reading the equation. On iPad also check whether a hand obscures the join and whether the player can reverse an unintended choice. Character likeness, touch handling in the game, and physical-iPad play remain open.

| Item | Stage | Owner decision |
| --- | --- | --- |
| Player-controlled joining and splitting | Core mechanic | Required by owner |
| Boardwalk lantern encounter and proposed controls | Storyboard / interaction study | Awaiting owner review |
| Character transformations in Lore Coast | In-game animation and iPad build | Pending design and implementation |
