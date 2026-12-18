<script lang="ts">
  import EyeIcon from '@lucide/svelte/icons/eye'
  import EyeOffIcon from '@lucide/svelte/icons/eye-off'
  import KeyRoundIcon from '@lucide/svelte/icons/key-round'
  import LogInIcon from '@lucide/svelte/icons/log-in'
  import LogOutIcon from '@lucide/svelte/icons/log-out'
  import ShieldCheckIcon from '@lucide/svelte/icons/shield-check'
  import Trash2Icon from '@lucide/svelte/icons/trash-2'
  import { Button } from '$lib/components/ui/button/index.js'
  import { Input } from '$lib/components/ui/input/index.js'
  import { Label } from '$lib/components/ui/label/index.js'
  import type { PsuAuthStatus } from '$lib/psu'
  import CompactStack from './CompactStack.svelte'
  import DashboardCard from './DashboardCard.svelte'
  import type { Tone } from '../types'

  let {
    connected,
    busy,
    auth,
    canWrite,
    authenticated,
    showPassword = $bindable<boolean>(),
    passwordField = $bindable<string>(),
    openPasswordDialog,
    login,
    logout,
    clearPassword,
    setTelemetryPublic,
    passwordError,
  }: {
    connected: boolean
    busy: string
    auth: PsuAuthStatus | null
    canWrite: boolean
    authenticated: boolean
    showPassword: boolean
    passwordField: string
    openPasswordDialog: () => void
    login: (password: string) => void | Promise<void>
    logout: () => void | Promise<void>
    clearPassword: () => void | Promise<void>
    setTelemetryPublic: (enabled: boolean) => void | Promise<void>
    passwordError: string
  } = $props()

  // Unlocking needs nothing but the password; setting or changing it opens a dialog.
  let passwordConfigured = $derived(auth?.configured === true)
  let needsUnlock = $derived(passwordConfigured && !authenticated)
  let passwordButtonLabel = $derived(passwordConfigured ? 'Change password' : 'Set password')
  let actionDisabled = $derived(!connected || busy !== '')
  let unlockDisabled = $derived(busy !== '' || passwordField.length === 0)
  let stateLabel = $derived(
    !connected
      ? 'Bridge disconnected'
      : auth == null
        ? 'Unknown (older firmware)'
        : !auth.configured
          ? 'Open - no password'
          : authenticated
            ? 'Unlocked'
            : 'Locked',
  )
  let stateTone = $derived((!connected || auth == null
    ? 'muted'
    : !auth.configured
      ? 'warn'
      : authenticated
        ? 'good'
        : 'muted') as Tone)
  let telemetryLabel = $derived(auth?.telemetryPublic ? 'Public' : 'Password required')
</script>

<DashboardCard title="Security" description={stateLabel} icon={ShieldCheckIcon}>
  <div class="min-w-0 overflow-hidden rounded-[8px] border bg-card text-sm" aria-live="polite">
    <div class="grid -mb-px -mr-px">
      <CompactStack label="Password" value={auth?.configured ? 'Set' : 'Not set'} tone={auth?.configured ? 'good' : 'warn'} />
      <CompactStack label="Telemetry" value={telemetryLabel} tone={auth?.telemetryPublic ? 'warn' : 'good'} />
      <CompactStack label="State" value={stateLabel} tone={stateTone} />
    </div>
  </div>

  {#if !connected}
    <p class="text-sm text-muted-foreground">Connect to the bridge to manage its password.</p>
  {:else if auth == null}
    <p class="text-sm text-muted-foreground">
      This firmware does not report login state, so password protection is unavailable.
    </p>
  {:else if needsUnlock}
    <form
      class="grid min-w-0 gap-3 border-t pt-4"
      onsubmit={(event) => {
        event.preventDefault()
        void login(passwordField)
      }}
    >
      <div class="grid min-w-0 gap-2">
        <Label for="auth-unlock">Bridge password</Label>
        <div class="flex min-w-0 gap-2">
          <Input
            id="auth-unlock"
            type={showPassword ? 'text' : 'password'}
            bind:value={passwordField}
            autocomplete="current-password"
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
      <Button type="submit" disabled={unlockDisabled}>
        <LogInIcon />
        Unlock
      </Button>
    </form>
    {#if passwordError}
      <div class="min-w-0 break-words rounded-md border border-amber-500/45 bg-amber-500/10 px-3 py-2 text-xs text-amber-900 dark:text-amber-100">
        {passwordError}
      </div>
    {/if}
  {:else}
    <Button
      type="button"
      variant="outline"
      class="w-full justify-center"
      onclick={openPasswordDialog}
      disabled={actionDisabled || !canWrite}
    >
      <KeyRoundIcon />
      {passwordButtonLabel}
    </Button>
  {/if}

  {#if auth?.configured}
    <div class="grid gap-3 border-t pt-4">
      <label class="flex items-center justify-between gap-3 text-sm">
        <span class="grid min-w-0 gap-0.5">
          <span class="font-medium">Telemetry viewable without a password</span>
          <span class="text-xs text-muted-foreground">
            Readings stay visible; switches and settings still need a login.
          </span>
        </span>
        <input
          class="size-4 shrink-0 accent-primary"
          type="checkbox"
          checked={auth.telemetryPublic}
          disabled={actionDisabled || !canWrite}
          onchange={(event) => void setTelemetryPublic(event.currentTarget.checked)}
        />
      </label>

      <div class="grid min-w-0 gap-2">
        {#if authenticated}
          <Button variant="outline" onclick={logout} disabled={busy !== ''}>
            <LogOutIcon />
            Sign out
          </Button>
        {/if}
        <Button
          variant="destructive"
          onclick={clearPassword}
          disabled={actionDisabled || !canWrite}
        >
          <Trash2Icon />
          Remove password
        </Button>
      </div>
    </div>
  {/if}
</DashboardCard>
