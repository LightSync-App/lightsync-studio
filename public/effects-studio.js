import { MAX_EFFECT_CLIPS, normalizeShowPlan, sampleTorch, showStateAt } from './safety.js';
import { lucide } from './lucide.js';

const STORAGE_KEY = 'lightsync.effects-studio.v1';
const SNAP_MS = 100;
const DEFAULT_SCORE_MS = 60_000;
const MAX_SLOTS = 5;
const MAX_CUES = MAX_EFFECT_CLIPS;
const MAX_LEGACY_CUES = 24;
const MIN_CLIP_MS = 100;
const DEFAULT_CLIP_MS = 10_000;
const ZOOM_LEVELS = [12, 18, 24, 30, 45, 60, 90, 120, 180];
const SUPPORTED_EFFECTS = new Set(['pulse', 'doubleBeat', 'heartbeat', 'beacon', 'siren', 'sparkle', 'twinkle', 'morse', 'march', 'stutter', 'crescendo', 'solid', 'rapidSparkle']);

export function compileEffectCues(effect, { screenColor = '#25c3e8', accentColor = '#a855f7', rate = 1.2, enhancedProtection = true, loop = false } = {}) {
  if (typeof loop !== 'boolean') throw new Error('Loop must be enabled or disabled.');
  if (Array.isArray(effect?.clips)) {
    const clips = effect.clips.map(({ id: _id, ...clip }) => clip);
    const result = normalizeShowPlan({ durationMs: effect.durationMs, clips, ...(loop ? { loop: true } : {}) }, enhancedProtection);
    if (!result.ok) throw new Error(result.error);
    return result.plan;
  }
  if (loop) throw new Error('Only duration-based effects can loop.');
  const durationSeconds = Number(effect?.durationSeconds);
  const cues = Array.isArray(effect?.cues) ? effect.cues : [];
  if (!Number.isFinite(durationSeconds) || durationSeconds < 1 || durationSeconds > 600) throw new Error('Score length must be between 1 second and 10 minutes.');
  if (!cues.length || cues.length > MAX_LEGACY_CUES) throw new Error(`A score can contain between 1 and ${MAX_LEGACY_CUES} cues.`);
  const sorted = [...cues].sort((a, b) => a.atMs - b.atMs);
  const compiled = sorted.map((cue, index) => {
    if (!Number.isSafeInteger(cue.atMs) || cue.atMs < 0 || cue.atMs >= durationSeconds * 1000 || (index === 0 && cue.atMs !== 0) || (index > 0 && cue.atMs - sorted[index - 1].atMs < 1000)) {
      throw new Error('Cues must start at 0 seconds and remain at least 1 second apart.');
    }
    if (!SUPPORTED_EFFECTS.has(cue.effect)) throw new Error('A timeline cue has an unsupported effect.');
    if (cue.group !== null && cue.group !== undefined && (!Number.isSafeInteger(cue.group) || cue.group < 0 || cue.group >= 6)) throw new Error('A cue targets an invalid section.');
    return { at: cue.atMs, effect: cue.effect, rate, screenColor, accentColor, group: cue.group ?? null };
  });
  return { durationMs: durationSeconds * 1000, cues: compiled };
}

export function serializeEffect(effect) {
  const plan = compileEffectCues(effect, { loop: true });
  if (!Array.isArray(plan.clips)) throw new Error('Only duration-based effects can be exported.');
  const name = String(effect?.name || '').trim().slice(0, 32) || 'Custom effect';
  return JSON.stringify({
    format: 'lightsync-effect-v1',
    name,
    durationMs: plan.durationMs,
    loop: true,
    clips: plan.clips,
  }, null, 2);
}

function effectPlanIdentity(plan) {
  if (!plan || plan.loop !== true || !Array.isArray(plan.clips)) return null;
  return JSON.stringify({
    durationMs: plan.durationMs,
    loop: true,
    clips: plan.clips.map(({ at, endAt, effect, rate, screenColor, accentColor, group, outputMode }) => [
      at, endAt, effect, rate, screenColor, accentColor, group ?? null, outputMode ?? 'device',
    ]),
  });
}

export function findActiveSavedEffect(saved, plan, enhancedProtection = true) {
  const activeIdentity = effectPlanIdentity(plan);
  if (!activeIdentity || !Array.isArray(saved)) return -1;
  return saved.findIndex((item) => {
    if (!item) return false;
    try {
      return effectPlanIdentity(compileEffectCues(item, { enhancedProtection, loop: true })) === activeIdentity;
    } catch {
      return false;
    }
  });
}

function clone(value) { return JSON.parse(JSON.stringify(value)); }
function snap(value) { return Math.max(0, Math.round(value / SNAP_MS) * SNAP_MS); }
function formatTimecode(ms) {
  const total = Math.max(0, ms) / 1000, whole = Math.floor(total);
  const hours = Math.floor(whole / 3600), minutes = Math.floor(whole / 60) % 60, seconds = whole % 60, fraction = Math.round((total - whole) * 10);
  return `${String(hours).padStart(2, '0')}:${String(minutes).padStart(2, '0')}:${String(seconds).padStart(2, '0')}${fraction ? `.${fraction}` : ''}`;
}
function parseTimecode(value) {
  const parts = String(value).trim().split(':');
  if (parts.some((part) => part === '' || !Number.isFinite(Number(part)))) return NaN;
  if (parts.length === 1) return Number(parts[0]) * 1000;
  if (parts.length === 2) return (Number(parts[0]) * 60 + Number(parts[1])) * 1000;
  if (parts.length === 3) return (Number(parts[0]) * 3600 + Number(parts[1]) * 60 + Number(parts[2])) * 1000;
  return NaN;
}
function createClip(effect, at, duration, group, defaults) {
  return {
    id: `${Date.now()}-${Math.random().toString(36).slice(2, 8)}`,
    at,
    endAt: at + duration,
    effect,
    rate: defaults.rate,
    screenColor: defaults.screenColor,
    accentColor: defaults.accentColor,
    group,
    outputMode: 'device',
  };
}
function cleanClips(clips, durationMs) {
  if (!Array.isArray(clips)) return [];
  return clips.slice(0, MAX_CUES).filter((clip) => clip && Number.isSafeInteger(clip.at) && Number.isSafeInteger(clip.endAt) && clip.at >= 0 && clip.endAt > clip.at && clip.endAt <= durationMs && SUPPORTED_EFFECTS.has(clip.effect))
    .map((clip) => ({ id: clip.id || `${Date.now()}-${Math.random().toString(36).slice(2, 8)}`, at: clip.at, endAt: clip.endAt, effect: clip.effect, rate: Number.isFinite(clip.rate) ? clip.rate : 1.2, screenColor: /^#[\da-f]{6}$/i.test(clip.screenColor) ? clip.screenColor.toLowerCase() : '#25c3e8', accentColor: /^#[\da-f]{6}$/i.test(clip.accentColor) ? clip.accentColor.toLowerCase() : '#a855f7', group: Number.isSafeInteger(clip.group) ? clip.group : null, outputMode: ['device', 'screen', 'torch'].includes(clip.outputMode) ? clip.outputMode : 'device' }));
}
function readSlots() {
  try {
    const value = JSON.parse(localStorage.getItem(STORAGE_KEY) || '[]');
    if (!Array.isArray(value)) return Array(MAX_SLOTS).fill(null);
    return Array.from({ length: MAX_SLOTS }, (_unused, index) => {
      const item = value[index];
      if (!item || typeof item.name !== 'string') return null;
      if (Array.isArray(item.clips) && Number.isSafeInteger(item.durationMs) && item.durationMs >= 1000) {
        return { name: item.name.slice(0, 32), durationMs: item.durationMs, clips: cleanClips(item.clips, item.durationMs) };
      }
      if (!Number.isSafeInteger(item.durationSeconds) || !Array.isArray(item.cues)) return null;
      const durationMs = Math.max(1000, Math.min(Number.MAX_SAFE_INTEGER, item.durationSeconds * 1000));
      const cues = item.cues.slice(0, MAX_CUES).filter((cue) => cue && Number.isSafeInteger(cue.atMs) && SUPPORTED_EFFECTS.has(cue.effect)).sort((a, b) => a.atMs - b.atMs);
      const clips = cues.map((cue, cueIndex) => ({
        id: `${Date.now()}-${index}-${cueIndex}`,
        at: Math.max(0, cue.atMs),
        endAt: Math.min(durationMs, cues[cueIndex + 1]?.atMs ?? durationMs),
        effect: cue.effect,
        rate: 1.2,
        screenColor: '#25c3e8',
        accentColor: '#a855f7',
        group: Number.isSafeInteger(cue.group) ? cue.group : null,
      })).filter((clip) => clip.endAt > clip.at);
      return { name: item.name.slice(0, 32), durationMs, clips };
    });
  } catch { return Array(MAX_SLOTS).fill(null); }
}

export function initializeEffectsStudio({ effects, getSections, getDefaults, getPaletteColors = () => [], pickColor, onApply, notify }) {
  const $ = (selector) => document.querySelector(selector);
  const slots = $('#effects-studio-slots-list'), emptyLibrary = $('#effects-studio-empty-library');
  const library = $('#effects'), libraryHome = $('#effects-light-design-home'), libraryDock = $('#effects-studio-library');
  const editorCard = document.querySelector('.effects-studio-card');
  const timeline = $('#effects-studio-timeline'), ruler = $('#effects-studio-ruler'), tracks = $('#effects-studio-tracks');
  const properties = document.querySelector('.effects-studio-properties');
  const playhead = $('#effects-studio-playhead'), previewToggle = $('#effects-studio-preview-toggle');
  const zoomIn = $('#effects-studio-zoom-in'), zoomOut = $('#effects-studio-zoom-out');
  if (!slots || !emptyLibrary || !library || !libraryHome || !libraryDock || !editorCard || !timeline || !ruler || !tracks || !properties || !playhead || !previewToggle || !zoomIn || !zoomOut) return;

  let saved = readSlots();
  let working = { name: '', durationMs: DEFAULT_SCORE_MS, clips: [] };
  let activePlan = null;
  let selectedId = null, editingSlot = -1, pointerDrag = null, copiedClip = null, zoomIndex = 3;
  let previewTimeMs = 0, previewPlaying = false, previewStartedAt = 0, previewFrame = null;
  const tell = (message) => notify?.(message);
  const activeSlot = () => findActiveSavedEffect(saved, activePlan, defaults().enhancedProtection);
  const applyPlan = (plan) => {
    const applied = onApply(plan);
    if (applied === false) return false;
    const previousSlot = activeSlot();
    activePlan = plan;
    if (activeSlot() !== previousSlot) renderSlots();
    return true;
  };
  const clipById = (id) => working.clips.find((clip) => clip.id === id);
  const defaults = () => {
    const value = getDefaults() || {};
    return {
      screenColor: /^#[\da-f]{6}$/i.test(value.screenColor) ? value.screenColor.toLowerCase() : '#25c3e8',
      accentColor: /^#[\da-f]{6}$/i.test(value.accentColor) ? value.accentColor.toLowerCase() : '#a855f7',
      rate: Number.isFinite(value.rate) ? value.rate : 1.2,
      enhancedProtection: value.enhancedProtection !== false,
    };
  };
  const downloadEffect = (item) => {
    try {
      const json = serializeEffect(item);
      const url = URL.createObjectURL(new Blob([json], { type: 'application/json' }));
      const slug = String(item.name || 'custom-effect').trim().replace(/[^a-z0-9_-]+/gi, '-').replace(/^-+|-+$/g, '') || 'custom-effect';
      const link = document.createElement('a');
      link.href = url; link.download = `lightsync-${slug}.json`; link.click();
      setTimeout(() => URL.revokeObjectURL(url), 1000);
      tell(`Exported “${item.name || 'Custom effect'}” as JSON.`);
    } catch (error) { tell(error.message); }
  };
  const playSavedEffect = (item) => {
    try {
      const plan = compileEffectCues(item, { ...defaults(), loop: true });
      applyPlan(plan);
    } catch (error) { tell(error.message); }
  };
  const setWorking = (item, slot) => {
    working = { name: item?.name || '', durationMs: item?.durationMs || DEFAULT_SCORE_MS, clips: cleanClips(item?.clips || [], item?.durationMs || DEFAULT_SCORE_MS) };
    selectedId = null;
    editingSlot = slot;
    stopPreview();
    previewTimeMs = 0;
    $('#effects-studio-name').value = working.name;
    renderSlots();
    renderTimeline();
    renderProperties();
  };
  const updateSections = () => {
    const select = $('#effects-studio-property-section'), current = select.value;
    select.replaceChildren(new Option('Everyone', 'all'), ...getSections().map((section) => new Option(section.name, String(section.index))));
    if ([...select.options].some((option) => option.value === current)) select.value = current;
  };
  const renderPlayhead = () => {
    const geometry = scoreGeometry();
    const x = previewTimeMs * geometry.pxPerMs;
    tracks.style.setProperty('--playhead-x', `${x}px`);
    const marker = $('#effects-studio-playhead-marker');
    if (marker) marker.style.left = `${x}px`;
    playhead.max = String(working.durationMs);
    playhead.value = String(Math.min(working.durationMs, previewTimeMs));
    $('#effects-studio-playhead-time').textContent = formatTimecode(previewTimeMs);
  };
  const renderPreview = () => {
    const effectName = $('#effects-studio-preview-effect'), swatch = $('#effects-studio-preview-swatch');
    const colorLabel = $('#effects-studio-preview-color'), torch = $('#effects-studio-preview-torch');
    const hasClips = working.clips.length > 0;
    previewToggle.disabled = !hasClips;
    $('#effects-studio-save').disabled = !hasClips;
    $('#effects-studio-apply').disabled = !hasClips;
    $('#effects-studio-export').disabled = !hasClips;
    if (!working.clips.length) {
      effectName.textContent = 'No effect at playhead';
      swatch.style.backgroundColor = 'transparent';
      swatch.textContent = '—';
      colorLabel.textContent = 'Screen output · —';
      torch.classList.remove('is-on');
      torch.textContent = 'Torch off';
      return;
    }
    const plan = compileEffectCues(working, defaults());
    const groupIndex = clipById(selectedId)?.group ?? null;
    const baseState = { status: 'running', startedAt: 0, torchEnabled: true, screenMode: true, showPlan: plan };
    const state = showStateAt(baseState, previewTimeMs, groupIndex);
    const activeCues = state.activeCues || [];
    if (!activeCues.length) {
      effectName.textContent = 'No effect at playhead';
      swatch.style.backgroundColor = 'transparent';
      swatch.textContent = '—';
      colorLabel.textContent = 'No output · —';
    } else {
      const names = activeCues.map((clip) => effects.find(([id]) => id === clip.effect)?.[1] || clip.effect);
      effectName.textContent = names.join(' + ');
      swatch.style.backgroundColor = state.screenColor;
      swatch.textContent = '';
      const outputModes = [...new Set(activeCues.map((clip) => clip.outputMode || 'device'))];
      const outputLabel = outputModes.length > 1 ? 'Mixed output' : { device: 'Device output', screen: 'Screen output', torch: 'Flashlight output' }[outputModes[0]];
      colorLabel.textContent = `${outputLabel} · ${state.screenColor.toUpperCase()}`;
    }
    const activeMode = state.outputMode || 'device';
    const torchOn = sampleTorch(state, previewTimeMs, 0, 0, 1, activeMode === 'screen' ? 'screen' : 'torch');
    torch.classList.toggle('is-on', torchOn);
    torch.textContent = activeMode === 'screen' ? 'Screen selected' : torchOn ? 'Flashlight pulse' : activeMode === 'torch' ? 'Flashlight ready' : 'Device setting';
  };
  const updatePreviewTime = (timeMs, snapToGrid = false) => {
    const bounded = Math.max(0, Math.min(working.durationMs, timeMs));
    previewTimeMs = Math.max(0, Math.min(working.durationMs, snapToGrid ? snap(bounded) : bounded));
    renderPlayhead();
    renderPreview();
  };
  const pausePreview = () => {
    previewPlaying = false;
    if (previewFrame !== null) cancelAnimationFrame(previewFrame);
    previewFrame = null;
    previewToggle.innerHTML = `${lucide('play', 14)}<span>Play preview</span>`;
    previewToggle.setAttribute('aria-pressed', 'false');
  };
  const stopPreview = () => {
    pausePreview();
    updatePreviewTime(0);
  };
  const tickPreview = () => {
    if (!previewPlaying) return;
    const elapsed = performance.now() - previewStartedAt;
    if (elapsed >= working.durationMs) {
      updatePreviewTime(working.durationMs);
      pausePreview();
      return;
    }
    updatePreviewTime(elapsed);
    previewFrame = requestAnimationFrame(tickPreview);
  };
  const startPreview = () => {
    if (previewTimeMs >= working.durationMs) updatePreviewTime(0);
    previewPlaying = true;
    previewStartedAt = performance.now() - previewTimeMs;
    previewToggle.innerHTML = `${lucide('pause', 14)}<span>Pause preview</span>`;
    previewToggle.setAttribute('aria-pressed', 'true');
    previewFrame = requestAnimationFrame(tickPreview);
  };
  const renderSlots = () => {
    slots.replaceChildren();
    const selectedSlot = activeSlot();
    for (let index = 0; index < MAX_SLOTS; index++) {
      const item = saved[index];
      if (!item) {
        const button = document.createElement('button');
        button.type = 'button'; button.className = 'effects-studio-slot';
        button.textContent = `+ Slot ${index + 1}`;
        button.setAttribute('aria-label', `Create effect in slot ${index + 1}`);
        button.addEventListener('click', () => {
          setWorking({ name: '', durationMs: DEFAULT_SCORE_MS, clips: [] }, index);
          $('[data-step="effects"]').click();
        });
        slots.append(button);
        continue;
      }
      const card = document.createElement('div'), playButton = document.createElement('button'), title = document.createElement('strong'), summary = document.createElement('span'), actions = document.createElement('div');
      card.className = `effects-studio-slot-card${editingSlot === index || selectedSlot === index ? ' selected' : ''}`;
      playButton.type = 'button';
      playButton.className = `effect-button effects-studio-slot-play${selectedSlot === index ? ' selected' : ''}`;
      playButton.setAttribute('aria-label', `Apply ${item.name} as a looping effect`);
      playButton.setAttribute('aria-pressed', String(selectedSlot === index));
      title.className = 'effects-studio-slot-name'; title.textContent = item.name;
      const durationSeconds = Math.round(item.durationMs / 1000);
      const durationLabel = durationSeconds >= 60
        ? `${Math.floor(durationSeconds / 60)}:${String(durationSeconds % 60).padStart(2, '0')}`
        : `${durationSeconds}s`;
      summary.textContent = `Loop · ${item.clips.length} ${item.clips.length === 1 ? 'clip' : 'clips'} · ${durationLabel}`;
      playButton.append(title, summary);
      playButton.addEventListener('click', () => playSavedEffect(item));
      actions.className = 'effects-studio-slot-actions';
      const editButton = document.createElement('button');
      editButton.type = 'button'; editButton.className = 'effects-studio-slot-action';
      editButton.innerHTML = `${lucide('pencil', 12)}<span>Edit</span>`; editButton.setAttribute('aria-label', `Edit ${item.name}`);
      editButton.addEventListener('click', () => {
        setWorking(item, index);
        $('[data-step="effects"]').click();
      });
      const exportButton = document.createElement('button');
      exportButton.type = 'button'; exportButton.className = 'effects-studio-slot-action';
      exportButton.innerHTML = `${lucide('file', 12)}<span>JSON</span>`; exportButton.setAttribute('aria-label', `Export ${item.name} as JSON`);
      exportButton.addEventListener('click', () => downloadEffect(item));
      actions.append(editButton, exportButton);
      card.append(playButton, actions); slots.append(card);
    }
    $('#effects-studio-slot-count').textContent = `${saved.filter(Boolean).length} / ${MAX_SLOTS}`;
    emptyLibrary.classList.toggle('hidden', saved.some(Boolean));
  };
  const mountEffectLibrary = (step) => {
    const docked = step === 'effects';
    const target = docked ? libraryDock : libraryHome;
    if (library.parentElement !== target) target.append(library);
    library.querySelectorAll('[data-effect]').forEach((button) => { button.draggable = docked; });
  };
  const scoreGeometry = () => {
    const durationMs = Math.max(1000, working.durationMs);
    const width = Math.min(800_000, Math.max(640, durationMs / 1000 * ZOOM_LEVELS[zoomIndex]));
    const pixelsPerSecond = width / (durationMs / 1000);
    return { width, pxPerMs: width / durationMs, pixelsPerSecond };
  };
  const updateZoom = () => {
    const label = $('#effects-studio-zoom-label');
    label.textContent = `${scoreGeometry().pixelsPerSecond} px/s`;
    zoomIn.disabled = zoomIndex >= ZOOM_LEVELS.length - 1;
    zoomOut.disabled = zoomIndex <= 0;
  };
  const renderTimeline = () => {
    previewTimeMs = Math.min(previewTimeMs, working.durationMs);
    const geometry = scoreGeometry();
    timeline.style.setProperty('--score-width', `${geometry.width}px`);
    timeline.style.setProperty('--minor-step', `${Math.max(1.2, geometry.pixelsPerSecond / 10)}px`);
    timeline.style.setProperty('--major-step', `${geometry.pixelsPerSecond * 5}px`);
    $('#effects-timeline-end-label').textContent = formatTimecode(working.durationMs);
    updateZoom();

    ruler.replaceChildren();
    const gutter = document.createElement('span'), rulerTrack = document.createElement('div');
    gutter.className = 'effects-ruler-gutter'; rulerTrack.className = 'effects-ruler-track';
    gutter.textContent = 'LANE';
    const playheadMarker = document.createElement('span');
    playheadMarker.id = 'effects-studio-playhead-marker'; playheadMarker.className = 'effects-playhead-marker'; playheadMarker.dataset.dragKind = 'playhead';
    playheadMarker.setAttribute('aria-hidden', 'true');
    const endHandle = document.createElement('button');
    endHandle.type = 'button'; endHandle.className = 'effects-score-end-handle'; endHandle.dataset.dragKind = 'score-end';
    endHandle.setAttribute('aria-label', `Drag score end, currently ${formatTimecode(working.durationMs)}`);
    const tickIntervals = [5_000, 10_000, 15_000, 30_000, 60_000, 120_000, 300_000, 600_000, 1_800_000, 3_600_000];
    const tickInterval = tickIntervals.find((interval) => working.durationMs / interval <= 48) || Math.ceil(working.durationMs / 48 / 3_600_000) * 3_600_000;
    for (let time = 0; time <= working.durationMs; time += tickInterval) {
      const tick = document.createElement('span'); tick.className = 'effects-ruler-tick';
      tick.style.left = `${time * geometry.pxPerMs}px`;
      tick.textContent = formatTimecode(time);
      rulerTrack.append(tick);
    }
    rulerTrack.append(playheadMarker, endHandle); ruler.append(gutter, rulerTrack);

    tracks.replaceChildren();
    const sections = getSections();
    const lanes = [{ index: null, name: 'Everyone' }, ...sections.map((section) => ({ index: section.index, name: section.name }))];
    for (const laneInfo of lanes) {
      const row = document.createElement('div'), label = document.createElement('div'), lane = document.createElement('div');
      row.className = 'effects-track';
      label.className = 'effects-track-label'; label.textContent = laneInfo.name;
      lane.className = 'effects-track-lane'; lane.dataset.group = laneInfo.index === null ? 'all' : String(laneInfo.index);
      for (const clip of working.clips.filter((item) => item.group === laneInfo.index)) {
        const definition = effects.find(([id]) => id === clip.effect);
        const button = document.createElement('button');
        button.type = 'button'; button.className = `effects-timeline-clip${clip.id === selectedId ? ' selected' : ''}`;
        button.dataset.clipId = clip.id;
        button.style.left = `${clip.at * geometry.pxPerMs}px`;
        button.style.width = `${Math.max(8, (clip.endAt - clip.at) * geometry.pxPerMs)}px`;
        button.style.setProperty('--clip-color', clip.screenColor);
        button.setAttribute('aria-label', `${definition?.[1] || clip.effect}, ${formatTimecode(clip.at)} to ${formatTimecode(clip.endAt)}, ${laneInfo.name}, ${clip.outputMode || 'device'} output`);
        const start = document.createElement('span'), title = document.createElement('span'), end = document.createElement('span'), modeIcon = document.createElement('span');
        start.className = 'effects-clip-edge effects-clip-edge-start'; start.dataset.dragKind = 'trim-start';
        title.className = 'effects-timeline-clip-label'; title.textContent = definition?.[1] || clip.effect;
        end.className = 'effects-clip-edge effects-clip-edge-end'; end.dataset.dragKind = 'trim-end';
        modeIcon.className = 'effects-clip-output-icon'; modeIcon.innerHTML = lucide(clip.outputMode === 'screen' ? 'monitor' : clip.outputMode === 'torch' ? 'flashlight' : 'smartphone', 13);
        button.append(start, modeIcon, title, end);
        lane.append(button);
      }
      row.append(label, lane); tracks.append(row);
    }
    renderPlayhead();
    renderPreview();
  };
  const renderProperties = () => {
    const fields = $('#effects-studio-property-fields'), empty = $('#effects-studio-empty'), clip = clipById(selectedId);
    fields.classList.toggle('hidden', !clip); empty.classList.toggle('hidden', !!clip);
    $('#effects-studio-selected-label').textContent = clip ? effects.find(([id]) => id === clip.effect)?.[1] || clip.effect : 'No clip selected';
    if (!clip) return;
    const effectSelect = $('#effects-studio-property-effect');
    effectSelect.replaceChildren(...effects.map(([id, name]) => new Option(name, id)));
    effectSelect.value = clip.effect;
    document.querySelectorAll('#effects-studio-output-mode [data-output-mode]').forEach((button) => {
      const mode = button.dataset.outputMode;
      button.setAttribute('aria-pressed', String((clip.outputMode || 'device') === mode));
      button.classList.toggle('selected', (clip.outputMode || 'device') === mode);
    });
    $('#effects-studio-property-time').value = formatTimecode(clip.at);
    $('#effects-studio-property-end-time').value = formatTimecode(clip.endAt);
    $('#effects-studio-property-rate').value = String(clip.rate);
    updateSections();
    $('#effects-studio-property-section').value = clip.group === null ? 'all' : String(clip.group);
    const colors = $('#effects-studio-property-colors');
    colors.replaceChildren();
    for (const [property, label] of [['screenColor', 'Primary'], ['accentColor', 'Accent']]) {
      const row = document.createElement('div'), labelNode = document.createElement('span'), swatches = document.createElement('div');
      row.className = 'effects-studio-color-row';
      labelNode.className = 'effects-studio-color-label'; labelNode.textContent = label;
      swatches.className = 'effects-studio-color-swatches';
      const options = [...new Set([clip[property], ...(getPaletteColors() || [])].filter((color) => typeof color === 'string' && /^#[\da-f]{6}$/i.test(color)).map((color) => color.toLowerCase()))].slice(0, 64);
      for (const color of options) {
        const chip = document.createElement('button');
        chip.type = 'button'; chip.className = 'effects-studio-color-chip';
        chip.style.setProperty('--swatch-color', color);
        chip.setAttribute('aria-label', `${label} color ${color}`);
        chip.setAttribute('aria-pressed', String(color === clip[property].toLowerCase()));
        chip.title = color.toUpperCase();
        chip.addEventListener('click', () => { clip[property] = color; renderTimeline(); renderProperties(); });
        swatches.append(chip);
      }
      const picker = document.createElement('button');
      picker.type = 'button'; picker.className = 'effects-studio-color-picker';
      picker.innerHTML = `${lucide('palette', 14)}<span>More</span>`;
      picker.setAttribute('aria-label', `Choose ${label.toLowerCase()} color`);
      picker.addEventListener('click', async () => {
        const color = await pickColor?.(clip[property]);
        if (typeof color === 'string' && /^#[\da-f]{6}$/i.test(color)) {
          clip[property] = color.toLowerCase();
          renderTimeline(); renderProperties();
        }
      });
      row.append(labelNode, swatches, picker);
      colors.append(row);
    }
  };
  const addClip = (effect, atMs, group) => {
    if (working.clips.length >= MAX_CUES) { tell(`A score can contain up to ${MAX_CUES} clips.`); return; }
    if (!SUPPORTED_EFFECTS.has(effect)) return;
    const at = Math.min(Number.MAX_SAFE_INTEGER - DEFAULT_CLIP_MS, snap(Math.max(0, atMs))), endAt = at + DEFAULT_CLIP_MS;
    const clip = createClip(effect, at, DEFAULT_CLIP_MS, group, defaults());
    working.durationMs = Math.max(working.durationMs, endAt);
    working.clips.push(clip);
    selectedId = clip.id;
    renderTimeline(); renderProperties();
  };
  const nextClipStart = () => working.clips.reduce((end, clip) => Math.max(end, clip.endAt), 0);
  document.addEventListener('lightsync:add-effect-clip', (event) => addClip(event.detail?.effect, nextClipStart(), null));
  const dropAt = (event) => {
    event.preventDefault();
    const lane = event.target.closest('.effects-track-lane');
    if (!lane) return;
    const geometry = scoreGeometry(), rect = lane.getBoundingClientRect();
    const at = snap(Math.max(0, (event.clientX - rect.left) / geometry.pxPerMs));
    addClip(event.dataTransfer.getData('text/lightsync-effect'), at, lane.dataset.group === 'all' ? null : Number(lane.dataset.group));
  };
  const beginPointerDrag = (event) => {
    const handle = event.target.closest('[data-drag-kind]');
    const clipNode = event.target.closest('[data-clip-id]');
    const rulerTrackNode = event.target.closest('.effects-ruler-track');
    if (!handle && !clipNode && !rulerTrackNode) return;
    event.preventDefault();
    timeline.focus({ preventScroll: true });
    if (!handle && !clipNode && rulerTrackNode) {
      const rect = rulerTrackNode.getBoundingClientRect();
      updatePreviewTime((event.clientX - rect.left) / scoreGeometry().pxPerMs, true);
    }
    if (clipNode) {
      selectedId = clipNode.dataset.clipId;
      renderProperties();
    }
    const clip = clipNode ? clipById(clipNode.dataset.clipId) : null;
    pointerDrag = {
      kind: handle?.dataset.dragKind || (rulerTrackNode ? 'playhead' : 'move'),
      clipId: clip?.id || null,
      startX: event.clientX,
      startPlayhead: previewTimeMs,
      startAt: clip?.at ?? 0,
      startEndAt: clip?.endAt ?? working.durationMs,
      startDuration: working.durationMs,
      pxPerMs: scoreGeometry().pxPerMs,
    };
  };
  const movePointerDrag = (event) => {
    if (!pointerDrag) return;
    const delta = Math.round((event.clientX - pointerDrag.startX) / pointerDrag.pxPerMs / SNAP_MS) * SNAP_MS;
    if (pointerDrag.kind === 'playhead') {
      updatePreviewTime(pointerDrag.startPlayhead + delta, true);
      return;
    }
    if (pointerDrag.kind === 'score-end') {
      const minimum = working.clips.reduce((end, clip) => Math.max(end, clip.endAt), 1000);
      working.durationMs = Math.min(Number.MAX_SAFE_INTEGER, Math.max(minimum, snap(pointerDrag.startDuration + delta)));
    } else {
      const clip = clipById(pointerDrag.clipId);
      if (!clip) return;
      if (pointerDrag.kind === 'trim-start') clip.at = Math.max(0, Math.min(clip.endAt - MIN_CLIP_MS, snap(pointerDrag.startAt + delta)));
      else if (pointerDrag.kind === 'trim-end') clip.endAt = Math.min(Number.MAX_SAFE_INTEGER, Math.max(clip.at + MIN_CLIP_MS, snap(pointerDrag.startEndAt + delta)));
      else {
        clip.at = Math.max(0, Math.min(Number.MAX_SAFE_INTEGER - (pointerDrag.startEndAt - pointerDrag.startAt), snap(pointerDrag.startAt + delta)));
        clip.endAt = clip.at + pointerDrag.startEndAt - pointerDrag.startAt;
        const lane = [...tracks.children].find((row) => {
          const bounds = row.getBoundingClientRect();
          return event.clientY >= bounds.top && event.clientY < bounds.bottom;
        })?.querySelector('.effects-track-lane');
        if (lane) clip.group = lane.dataset.group === 'all' ? null : Number(lane.dataset.group);
      }
      working.durationMs = Math.max(working.durationMs, clip.endAt);
      if (pointerDrag.kind === 'move') {
        clip.at = Math.min(clip.at, working.durationMs - MIN_CLIP_MS);
        clip.endAt = clip.at + pointerDrag.startEndAt - pointerDrag.startAt;
      }
    }
    renderTimeline();
  };
  const finishPointerDrag = () => {
    if (!pointerDrag) return;
    pointerDrag = null;
    renderTimeline(); renderProperties();
  };
  const removeSelectedClip = () => {
    const index = working.clips.findIndex((clip) => clip.id === selectedId);
    if (index < 0) return false;
    working.clips.splice(index, 1); selectedId = null;
    renderTimeline(); renderProperties();
    return true;
  };
  const copySelectedClip = (cut = false) => {
    const clip = clipById(selectedId);
    if (!clip) return false;
    copiedClip = clone(clip);
    if (cut) removeSelectedClip();
    return true;
  };
  const pasteClip = () => {
    if (!copiedClip) return false;
    if (working.clips.length >= MAX_CUES) { tell(`A score can contain up to ${MAX_CUES} clips.`); return false; }
    const at = snap(previewTimeMs), duration = copiedClip.endAt - copiedClip.at;
    const groups = [{ index: null }, ...getSections()];
    const preferredGroup = clipById(selectedId)?.group ?? copiedClip.group;
    const group = groups.some((lane) => lane.index === preferredGroup) ? preferredGroup : null;
    const clip = { ...clone(copiedClip), id: `${Date.now()}-${Math.random().toString(36).slice(2, 8)}`, at, endAt: at + duration, group };
    working.durationMs = Math.max(working.durationMs, clip.endAt);
    working.clips.push(clip); selectedId = clip.id;
    renderTimeline(); renderProperties();
    return true;
  };
  const moveSelectedClip = (key, coarse = false) => {
    const clip = clipById(selectedId);
    if (!clip) return false;
    if (key === 'ArrowLeft' || key === 'ArrowRight') {
      const step = coarse ? 1000 : SNAP_MS, delta = key === 'ArrowLeft' ? -step : step;
      const duration = clip.endAt - clip.at;
      clip.at = Math.max(0, Math.min(Number.MAX_SAFE_INTEGER - duration, snap(clip.at + delta)));
      clip.endAt = clip.at + duration;
      working.durationMs = Math.max(working.durationMs, clip.endAt);
    } else {
      const lanes = [{ index: null }, ...getSections()];
      const currentIndex = lanes.findIndex((lane) => lane.index === clip.group);
      const nextIndex = Math.max(0, Math.min(lanes.length - 1, currentIndex + (key === 'ArrowUp' ? -1 : 1)));
      clip.group = lanes[nextIndex].index;
    }
    renderTimeline(); renderProperties();
    return true;
  };
  const changeClipTime = (field, input) => {
    const clip = clipById(selectedId), parsed = parseTimecode(input.value);
    if (!clip || !Number.isFinite(parsed) || parsed < 0 || parsed > Number.MAX_SAFE_INTEGER) { tell('Enter a valid score time such as 00:00:12.5.'); renderProperties(); return; }
    const value = Math.min(Number.MAX_SAFE_INTEGER, snap(parsed));
    if (field === 'start') clip.at = Math.min(value, clip.endAt - MIN_CLIP_MS);
    else clip.endAt = Math.max(value, clip.at + MIN_CLIP_MS);
    working.durationMs = Math.max(working.durationMs, clip.endAt);
    renderTimeline(); renderProperties();
  };
  const saveSlot = () => {
    const name = $('#effects-studio-name').value.trim();
    if (!name) { tell('Name this effect before saving it.'); $('#effects-studio-name').focus(); return; }
    try { compileEffectCues(working, defaults()); } catch (error) { tell(error.message); return; }
    const index = editingSlot >= 0 ? editingSlot : saved.findIndex((item) => !item);
    if (index < 0 || index >= MAX_SLOTS) { tell('All five effect slots are in use. Select a slot to replace one.'); return; }
    const previous = saved, next = saved.slice();
    next[index] = { name: name.slice(0, 32), durationMs: working.durationMs, clips: working.clips.map(({ id, ...clip }) => clip) };
    try {
      localStorage.setItem(STORAGE_KEY, JSON.stringify(next));
      saved = next; working.name = next[index].name; editingSlot = index;
      renderSlots(); tell(`Saved “${working.name}” to Light Design.`);
    } catch { saved = previous; tell('Could not save this effect in browser storage.'); }
  };

  $('#effects-studio-new').addEventListener('click', () => {
    const emptySlot = saved.findIndex((item) => !item);
    if (emptySlot < 0) { tell('All five Light Design slots are in use. Select a saved effect to replace it.'); return; }
    setWorking({ name: '', durationMs: DEFAULT_SCORE_MS, clips: [] }, emptySlot);
  });
  $('#effects-studio-name').addEventListener('input', (event) => {
    if (editingSlot >= 0) {
      const label = slots.children[editingSlot]?.querySelector('.effects-studio-slot-name');
      if (label) label.textContent = event.target.value || 'Untitled effect';
    }
  });
  $('#effects-studio-property-effect').addEventListener('change', (event) => {
    const clip = clipById(selectedId);
    if (clip) { clip.effect = event.target.value; renderTimeline(); renderProperties(); }
  });
  $('#effects-studio-property-time').addEventListener('change', (event) => changeClipTime('start', event.target));
  $('#effects-studio-property-end-time').addEventListener('change', (event) => changeClipTime('end', event.target));
  $('#effects-studio-property-rate').addEventListener('change', (event) => {
    const clip = clipById(selectedId), value = Number(event.target.value);
    if (clip && Number.isFinite(value)) clip.rate = Math.max(0, Math.min(3, value));
    renderTimeline(); renderProperties();
  });
  $('#effects-studio-output-mode').addEventListener('click', (event) => {
    const mode = event.target.closest('[data-output-mode]')?.dataset.outputMode, clip = clipById(selectedId);
    if (!clip || !['device', 'screen', 'torch'].includes(mode)) return;
    clip.outputMode = mode;
    renderTimeline(); renderProperties();
  });
  $('#effects-studio-property-section').addEventListener('change', (event) => {
    const clip = clipById(selectedId);
    if (clip) { clip.group = event.target.value === 'all' ? null : Number(event.target.value); renderTimeline(); renderProperties(); }
  });
  $('#effects-studio-remove-cue').addEventListener('click', removeSelectedClip);
  $('#effects-studio-save').addEventListener('click', saveSlot);
  $('#effects-studio-export').addEventListener('click', () => downloadEffect({ ...working, name: $('#effects-studio-name').value.trim() }));
  $('#effects-studio-preview-toggle').innerHTML = `${lucide('play', 14)}<span>Play preview</span>`;
  $('#effects-studio-save').innerHTML = `${lucide('save', 14)}<span>Save effect</span>`;
  $('#effects-studio-export').innerHTML = `${lucide('file', 14)}<span>Export JSON</span>`;
  $('#effects-studio-apply').innerHTML = `${lucide('sparkles', 14)}<span>Apply score</span>`;
  $('#effects-studio-remove-cue').innerHTML = `${lucide('trash', 14)}<span>Remove clip</span>`;
  $('#effects-studio-new').insertAdjacentHTML('afterbegin', lucide('plus', 15));
  const outputIcons = { device: 'smartphone', screen: 'monitor', torch: 'flashlight' };
  const outputLabels = { device: 'Device', screen: 'Screen', torch: 'Flashlight' };
  document.querySelectorAll('#effects-studio-output-mode [data-output-mode]').forEach((button) => {
    const mode = button.dataset.outputMode;
    button.innerHTML = `${lucide(outputIcons[mode], 14)}<span>${outputLabels[mode]}</span>`;
    button.title = `${outputLabels[mode]} output`;
  });
  playhead.addEventListener('input', () => {
    updatePreviewTime(Number(playhead.value), true);
    if (previewPlaying) previewStartedAt = performance.now() - previewTimeMs;
  });
  previewToggle.addEventListener('click', () => {
    if (previewPlaying) pausePreview();
    else startPreview();
  });
  $('#effects-studio-apply').addEventListener('click', () => {
    try { applyPlan(compileEffectCues(working, defaults())); } catch (error) { tell(error.message); }
  });
  zoomIn.innerHTML = lucide('zoomIn', 15);
  zoomOut.innerHTML = lucide('zoomOut', 15);
  zoomIn.addEventListener('click', () => { if (zoomIndex < ZOOM_LEVELS.length - 1) { zoomIndex++; renderTimeline(); } });
  zoomOut.addEventListener('click', () => { if (zoomIndex > 0) { zoomIndex--; renderTimeline(); } });
  $('#open-effects-studio-from-library').addEventListener('click', () => $('[data-step="effects"]').click());
  const clearDropTargets = () => tracks.querySelectorAll('.drop-target').forEach((lane) => lane.classList.remove('drop-target'));
  timeline.addEventListener('dragover', (event) => {
    if (!event.dataTransfer.types.includes('text/lightsync-effect')) return;
    const lane = event.target.closest('.effects-track-lane');
    if (!lane) return;
    event.preventDefault(); event.dataTransfer.dropEffect = 'copy';
    clearDropTargets(); lane.classList.add('drop-target');
  });
  timeline.addEventListener('dragleave', (event) => {
    const lane = event.target.closest('.effects-track-lane');
    if (lane && !lane.contains(event.relatedTarget)) lane.classList.remove('drop-target');
  });
  timeline.addEventListener('drop', (event) => {
    if (event.dataTransfer.types.includes('text/lightsync-effect')) dropAt(event);
    clearDropTargets();
  });
  tracks.addEventListener('pointerdown', beginPointerDrag);
  ruler.addEventListener('pointerdown', beginPointerDrag);
  timeline.addEventListener('pointerdown', () => timeline.focus({ preventScroll: true }), { capture: true });
  window.addEventListener('pointermove', movePointerDrag);
  window.addEventListener('pointerup', finishPointerDrag);
  window.addEventListener('pointercancel', finishPointerDrag);
  editorCard.addEventListener('keydown', (event) => {
    if (!timeline.contains(event.target) && !properties.contains(event.target)) return;
    if (event.target.closest('input, select, textarea, [contenteditable="true"]')) return;
    const clipNode = event.target.closest('[data-clip-id]');
    const clip = clipById(clipNode?.dataset.clipId || selectedId);
    const modifier = event.ctrlKey || event.metaKey;
    if (modifier && ['c', 'x'].includes(event.key.toLowerCase())) {
      if (copySelectedClip(event.key.toLowerCase() === 'x')) event.preventDefault();
      return;
    }
    if (modifier && event.key.toLowerCase() === 'v') {
      if (pasteClip()) event.preventDefault();
      return;
    }
    if (['Delete', 'Backspace'].includes(event.key)) {
      if (removeSelectedClip()) event.preventDefault();
      return;
    }
    if (!['ArrowLeft', 'ArrowRight', 'ArrowUp', 'ArrowDown'].includes(event.key)) return;
    if (!clip) return;
    event.preventDefault();
    moveSelectedClip(event.key, event.shiftKey);
  });
  renderSlots(); mountEffectLibrary(document.querySelector('[data-step].selected')?.dataset.step || 'show'); updateSections(); renderTimeline(); renderProperties();
  const sectionSource = $('#effect-target');
  if (sectionSource) new MutationObserver(updateSections).observe(sectionSource, { childList: true });
  return {
    renderActivePlan(plan) {
      const previousSlot = activeSlot();
      activePlan = plan;
      if (activeSlot() !== previousSlot) renderSlots();
    },
  };
}
