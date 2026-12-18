<script lang="ts">
  import EyeIcon from '@lucide/svelte/icons/eye'
  import EyeOffIcon from '@lucide/svelte/icons/eye-off'
  import KeyRoundIcon from '@lucide/svelte/icons/key-round'
  import XIcon from '@lucide/svelte/icons/x'
  import { Button } from '$lib/components/ui/button/index.js'
  import { Input } from '$lib/components/ui/input/index.js'
  import { Label } from '$lib/components/ui/label/index.js'

  let {
    mode,
    minLength,
    busy,
    showPassword = $bindable<boolean>(),
    passwordField = $bindable<string>(),
    confirmField = $bindable<string>(),
    passwordError,
    submit,
    close,
  }: {
    mode: 'set' | 'change'
    minLength: number
    busy: string
    showPassword: boolean
    passwordField: string
    confirmField: string
    passwordError: string
    submit: (event: SubmitEvent) => void | Promise<void>
    close: () => void
  } = $props()

  let submitDisabled = $derived(busy !== '' || passwordField.length < minLength || passwordField !== confirmField)
</script>

<div
  class="fixed inset-0 z-50 grid place-items-center bg-background/80 p-3 backdrop-blur-sm"
  role="presentation"
  onclick={(event) => {
    if (event.target === event.currentTarget) {
      close()
    }
  }}
>
  <div
    class="w-full max-w-md overflow-hidden rounded-[8px] border bg-card shadow-lg"
    role="dialog"
    aria-modal="true"
    aria-labelledby="password-dialog-title"
  >
    <header class="flex items-start justify-between gap-4 border-b p-4">
      <div class="min-w-0">
        <h2 id="password-dialog-title" class="text-base font-semibold">
          {mode === 'set' ? 'Set bridge password' : 'Change bridge password'}
        </h2>
        <p class="mt-1 text-sm text-muted-foreground">
          Use at least {minLength} characters. The password is never sent to the bridge; it only
          stores a verifier.
        </p>
      </div>
      <Button variant="ghost" size="icon-sm" onclick={close} aria-label="Close password dialog">
        <XIcon />
      </Button>
    </header>

    <form class="grid gap-3 p-4" onsubmit={submit}>
      <div class="grid gap-2">
        <Label for="password-dialog-new">{mode === 'set' ? 'New password' : 'Change password'}</Label>
        <div class="flex min-w-0 gap-2">
          <Input
            id="password-dialog-new"
            type={showPassword ? 'text' : 'password'}
            bind:value={passwordField}
            autocomplete="new-password"
            disabled={busy !== ''}
          />
          <Button
            type="button"
            variant="outline"
            size="icon"
            onclick={() => showPassword = !showPassword}
            disabled={busy !== ''}
            aria-label={showPassword ? 'Hide password' : 'Show password'}
          >
            {#if showPassword}
              <EyeOffIcon />
            {:else}
              <EyeIcon />
            {/if}
          </Button>
        </div>
      </div>
      <div class="grid gap-2">
        <Label for="password-dialog-confirm">Confirm password</Label>
        <Input
          id="password-dialog-confirm"
          type="password"
          bind:value={confirmField}
          autocomplete="new-password"
          disabled={busy !== ''}
        />
      </div>

      {#if passwordError}
        <div class="min-w-0 break-words rounded-md border border-amber-500/45 bg-amber-500/10 px-3 py-2 text-xs text-amber-900 dark:text-amber-100">
          {passwordError}
        </div>
      {/if}

      <Button type="submit" disabled={submitDisabled}>
        <KeyRoundIcon />
        {mode === 'set' ? 'Set password' : 'Change password'}
      </Button>
      <Button type="button" variant="ghost" onclick={close} disabled={busy !== ''}>
        Cancel
      </Button>
    </form>
  </div>
</div>
