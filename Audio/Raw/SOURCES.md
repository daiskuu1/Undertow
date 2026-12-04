# UNDERTOW audio sources

The recordings use [CC0 1.0](https://creativecommons.org/publicdomain/zero/1.0/). The processed masters are 48 kHz, 16-bit PCM WAV. We kept stereo for the interior rain bed and used mono for the sounds that need a location in the building. Names below match the Unreal import names.

| Asset | Recording and processing |
|---|---|
| S_Rain_Interior_Loop | [Rain (Heavy) From open window, KaleidacousticsAudio](https://freesound.org/people/KaleidacousticsAudio/sounds/630424/). Cut to 31 seconds with a crossfade for looping. |
| S_Foghorn | [Ship Horn - Fog Horn - Cruise Ship Grand Princess, coalcon](https://freesound.org/people/coalcon/sounds/636075/). Filtered to sit behind the rain. |
| S_Lift_Travel | [Elevator goes up, edhutschek](https://freesound.org/people/edhutschek/sounds/263829/). Includes the travel and doors from one ride. |
| S_Pipe_Knock | [Hitting a Pipe with a Hammer, brittmosel](https://freesound.org/people/brittmosel/sounds/530216/). Isolated one hit and softened the high frequencies. |
| S_Wardrobe_Creak | [Door Opening, Foxfire-](https://freesound.org/people/Foxfire-/sounds/702171/). Short wooden door movement. |
| S_Step_Concrete_01–03 | [Walking indoors on concrete floor 1, FOSSarts](https://freesound.org/people/FOSSarts/sounds/740419/). Three individual transients from the same recording for alternate steps. |
| S_Heartbeat | [Human Heartbeat (60 BPM), FenrirFangs](https://freesound.org/people/FenrirFangs/sounds/213181/). Low-pass filtered for the in-head pulse layer. |
| S_Breath | [Breathing, Unstoppable0](https://freesound.org/people/Unstoppable0/sounds/361869/). Trimmed at the edges for fades and proximity playback. |
| S_Radio_Static | [Cassette Tape Hiss, Robo9418](https://freesound.org/people/Robo9418/sounds/871027/). Four-second extract for tuning and the voicemail machine. |
| S_Radio_Melody | Original UNDERTOW melody and synthesizer voicing. Uses the tape hiss credited above as a low-level texture. |
| S_Grandmother_Voicemail, S_Grandmother_TooLate | Original UNDERTOW lines synthesized locally with the [Piper Cori High model](https://huggingface.co/rhasspy/piper-voices/blob/b15880f5cbc33fcfc97938b1f72411dc770e5bc4/en/en_GB/cori/high/MODEL_CARD), trained by Bryce Beattie on public-domain LibriVox recordings. The game ships processed WAVs. The voicemail uses the tape hiss credited above. |

The preparation script uses each sound's public high-quality player preview as input. Keep the existing WAV masters if a source page changes. The script caches source previews under the project's ignored `Saved` directory. The supplied masters can be imported directly without downloading anything again.

Keep the rain playing continuously. Put the foghorn, lift, and pipe away from the character and keep their tails audible. Play character and copied footsteps from distinct locations. Reserve the louder heartbeat and breath for the short Tenant sequence. The radio melody belongs in 3B and should sound small and local.
