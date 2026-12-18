<script lang="ts">
  import type { Tone } from '../types'

  let {
    label,
    value,
    tone,
  }: {
    label: string
    value: string
    tone: Tone
  } = $props()
</script>

<div class="grid min-w-0 gap-1 border-b border-r border-border bg-card px-3 py-2">
  <span class="min-w-0 text-xs font-semibold uppercase text-muted-foreground">{label}</span>
  <span
    class="min-w-0 break-words font-mono font-semibold [overflow-wrap:anywhere]"
    class:text-muted-foreground={tone === 'muted'}
    class:text-emerald-700={tone === 'good'}
    class:text-amber-700={tone === 'warn'}
    class:text-destructive={tone === 'bad'}
  >
    {value}
  </span>
</div>
