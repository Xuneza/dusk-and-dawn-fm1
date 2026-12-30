/* SPDX-License-Identifier: MPL-2.0
 * What the interface shows and what it is called. To add, move or rename a control, change this file only.
 *   [id, name, what it does, options]     options: end: [low, high] words · bipolar · zero: text at 0 */
window.DDLayout = {
  layers: [
    { key: 'drone', name: 'Drone', colour: '#ee6f86', about: 'The ground everything stands on' },
    { key: 'shade', name: 'Shade', colour: '#a994f5', about: 'Slow chords that lean on each other' },
    { key: 'bells', name: 'Bells', colour: '#f2b84b', about: 'The melody, and the silence around it' },
    { key: 'atmos', name: 'Atmosphere', colour: '#69c9dc', about: 'Wind, rain, fire and distance' }
  ],
  /* always in view */
  main: [
    ['master.sorrow', 'Sorrow', 'How heavy the whole mix sits: darker, lower, more worn'],
    ['gen.density', 'Density', 'How often anything happens. Low leaves long silences'],
    ['fx.reverb', 'Space', 'How much of the cathedral you hear'],
    ['master.volume', 'Volume', 'How loud you listen. It is not saved with the world']
  ],
  voice: [
    { name: 'Tone', items: [
      ['tone', 'Brightness', 'Opens or darkens this layer'],
      ['timbre', 'Character', 'How much edge and overtone the voice has'],
      ['detune', 'Detune', 'How far the copies of the voice drift apart'] ] },
    { name: 'Shape', items: [
      ['attack', 'Swell', 'How slowly each note arrives'],
      ['release', 'Fade', 'How long each note takes to leave'],
      ['send', 'Send to space', 'How much of this layer reaches the echo and the cathedral'] ] },
    { name: 'Movement', items: [
      ['breath', 'Breath', 'How deeply the tone rises and falls'],
      ['breathrate', 'Breath speed', 'How quickly it breathes'],
      ['activity', 'Presence', 'How often the composer calls on this layer'] ] }
  ],
  composer: [
    { name: 'Phrases', items: [
      ['gen.memory', 'Memory', 'High remembers its melody. Low keeps wandering'],
      ['gen.drift', 'Drift', 'How far harmony and register stray'],
      ['gen.pace', 'Breathing room', 'The rest between phrases'],
      ['gen.evolve', 'Arc', 'How strongly the three days change the music'] ] },
    { name: 'Chords', items: [
      ['gen.hold', 'Hold', 'How long chords hang in the air'],
      ['gen.spread', 'Spread', 'How widely chords are voiced'],
      ['gen.ghost', 'Ghosts', 'Faint high echoes of notes already gone'],
      ['gen.tempo', 'Tempo', 'Beats a minute before the days slow it down', { raw: true }] ] }
  ],
  effects: [
    { name: 'Cathedral', items: [
      ['fx.size', 'Size', 'How long the space rings'],
      ['fx.shimmer', 'Shimmer', 'A ghostly octave above the tail'],
      ['fx.damp', 'Darkness', 'How quickly the tail loses its light'] ] },
    { name: 'Tape', items: [
      ['fx.echotime', 'Echo time', 'The gap between repeats'],
      ['fx.echo', 'Echo repeats', 'How many times it comes back'],
      ['fx.wow', 'Wow', 'The slow pitch waver of a worn machine'],
      ['fx.warmth', 'Warmth', 'Gentle tape saturation'] ] },
    { name: 'Finish', items: [
      ['fx.tilt', 'Tilt', 'Left is dark, right is thin, centre is open', { bipolar: true }],
      ['fx.width', 'Width', 'From one point to the whole horizon'],
      ['fx.dust', 'Dust', 'Tape hiss and warm air'],
      ['fx.duck', 'Clear the way', 'The space steps back when notes are played'] ] }
  ],
  pads: [
    ['fx.freeze', 'Freeze', 'Hold the cathedral exactly as it sounds now'],
    ['fx.submerge', 'Submerge', 'Sink everything under dark water'],
    ['fx.surge', 'Shimmer surge', 'Lift the ghostly octave while this is on']
  ],
  speeds: [['Frozen', 'Time stands still. The music goes on'], ['Slow', 'Four minutes a phase'], ['Normal', 'Two minutes a phase, twenty for the journey'], ['Swift', 'Forty seconds a phase'], ['Haste', 'Ten seconds a phase']],
  phases: ['Dawn of the First Day', 'Noon of the First Day', 'Dusk of the First Day', 'Dawn of the Second Day', 'Noon of the Second Day', 'Dusk of the Second Day', 'Dawn of the Final Day', 'Noon of the Final Day', 'Dusk of the Final Day', 'The Final Hour'],
  places: ['The fields outside the Clock Tower', 'Walking west through the fields', 'The western swamp', 'The western swamp', 'Walking north out of the swamp', 'Beneath the volcano', 'Beneath the volcano', 'Limping south to the tower', 'The graveyard by the tower', 'The graveyard by the tower'],
  themes: [['lantern', 'Lantern'], ['bloodmoon', 'Blood moon'], ['ghostmist', 'Ghost mist'], ['mossruin', 'Moss ruin']],
  /* the FM-1 shortens names to fit its small screen */
  full: { 'HOLLOW CHR': 'Hollow choir', 'WEEP STRNG': 'Weeping strings', 'REED LAMNT': 'Reed lament', 'LAST BREAT': 'Last breath', 'BOWED GLAS': 'Bowed glass', 'CATH TOLL': 'Cathedral toll', 'WEEP LUTE': 'Weeping lute', 'LULL BOX': 'Lullaby box', 'FADE BRASS': 'Fading brass', 'HEAL HYMN': 'Healing hymn', 'DEEP RMBL': 'Deep rumble', 'RAIN REQUIM': 'Rain requiem', 'SUNK CHORUS': 'Sunk chorus', 'NAT MINOR': 'Natural minor', 'MIXOLYDN': 'Mixolydian', 'PHRYG DOM': 'Phrygian dominant', 'MAJ PENT': 'Major pentatonic' }
};
