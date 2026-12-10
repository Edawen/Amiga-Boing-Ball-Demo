# Audio architecture

Edward Teach Computing. Copyright © 2026 Edward Teach Computing. All rights reserved.

The standalone solver exposes analytical impacts through an optional observation buffer. The 120 Hz playback driver carries that buffer to the Boing world subsystem once per rendered update or user step. The world-owned audio adapter consumes each event sequence once, applies the local sound preferences, and asks Unreal to spawn a transient voice. Physics, camera, and Slate remain independent of the mixer.

Floor, wall and ceiling use distinct mono SoundWave assets. In spatial mode, Unreal places the source at the contact point and pans it from the local player camera. Attenuation uses a sphere with 1,350 cm inner radius and a 2,600 cm linear falloff. The nonspatial preference plays the same one-shot in 2D. The front plane uses the wall sound when enabled. There is no music, looping emitter, or reverb asset.

The master and bounce gains multiply an incoming-speed factor of `sqrt(min(speed / 1300, 1))`. Contacts below 25 cm/s are quiet. Zero gain, mute, disablement, or the default front-plane filter consume an event without a voice. A world allows up to six playing voices. An event arriving at capacity is consumed immediately and dropped. The adapter does not queue it for later.

A rendered update submits its solved events that frame. Audio retains fixed pitch at every playback rate. Higher rates can increase how often collisions occur in real time. Events collected in one catch-up frame may reach the mixer together. Pause stops active voices and accumulates no new impacts. Reset stops voices, clears the queued observations and reinitializes the event sequence. World teardown releases voices and assets.

v0.7.0 reduces the Windows mixer callback to 512 frames at 48 kHz. See [measured output latency](AUDIO_LATENCY.md) and [the audio profiling scopes](PERFORMANCE_ARCHITECTURE.md).

See [collision events](COLLISION_AUDIO_EVENTS.md), [synthesis](SOUND_SYNTHESIS.md) and [controls](AUDIO_CONTROLS.md).
