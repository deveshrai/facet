<!-- Made by tools/make-reference.py from about.txt. Change that, not this. -->
# Sound, video and camera

In `QtMultimedia`. Which formats play depends on the device.

[← API reference](README.md) · How to read it: [there](README.md#how-to-read-it)

[Video](#video) · [MediaPlayer](#mediaplayer) · [AudioOutput](#audiooutput) · [VideoOutput](#videooutput) · [SoundEffect](#soundeffect) · [CaptureSession](#capturesession) · [Camera](#camera) · [ImageCapture](#imagecapture) · [MediaRecorder](#mediarecorder) · [MediaDevices](#mediadevices) · [AudioInput](#audioinput) · [ScreenCapture](#screencapture) · [WindowCapture](#windowcapture) · [MediaMetaData](#mediametadata) · [MediaFormat](#mediaformat) · [AudioDevice](#audiodevice) · [CameraDevice](#cameradevice) · [PlaybackOptions](#playbackoptions) · [VideoSink](#videosink)

## Video

A film in a rectangle, with all that's needed to play it.

`import QtMultimedia` · has all that [`Item`](items.md#item) has · [Qt's page](https://doc.qt.io/qt-6/qml-qtmultimedia-video.html)

| Name | Kind | What it is |
|---|---|---|
| `source` | alias | The file or the address. |
| `autoPlay` | alias | Whether it begins by itself. |
| `playbackState` | alias | Playing, paused or stopped: `MediaPlayer.PlayingState`. |
| `position` | alias | Where it is, in milliseconds. |
| `duration` | alias | How long it is. |
| `volume` | alias | From 0 to 1. |
| `muted` | alias | Whether it's silent. |
| `loops` | alias | How many times. `MediaPlayer.Infinite` for ever. |
| `playbackRate` | alias | How fast, 1 being normal. |
| `fillMode` | alias | What to do when it has other proportions. |
| `seekable` | alias | Whether one can go to another place. |
| `error` | alias | What went wrong. |
| `errorString` | alias | The same in words. |
| `hasAudio` | alias | Whether there's sound in it. |
| `hasVideo` | alias | Whether there's a picture in it. |
| `metaData` | alias | Title, artist and so on. |

*Also there:* `bufferProgress`, `endOfStreamPolicy`, `mirrored`, `orientation`.

```qml
Video {
    width: 320
    height: 180
    source: "" // a file beside this one, or an address
    TapHandler { onTapped: parent.playbackState === MediaPlayer.PlayingState ? parent.pause() : parent.play() }
}
```

## MediaPlayer

Plays sound and films. For a picture it needs a `VideoOutput`.

`import QtMultimedia` · [Qt's page](https://doc.qt.io/qt-6/qml-qtmultimedia-mediaplayer.html)

| Name | Kind | What it is |
|---|---|---|
| `source` | url | The file or the address. |
| `audioOutput` | AudioOutput | An `AudioOutput`. Without one there's no sound. |
| `videoOutput` | QtObject | A `VideoOutput` for the picture. |
| `autoPlay` | bool | Whether it begins by itself. |
| `playing` | bool, read-only | Whether it plays. |
| `playbackState` | choice, read-only | Playing, paused or stopped. One of `MediaPlayer.StoppedState`, `MediaPlayer.PlayingState`, `MediaPlayer.PausedState`. |
| `mediaStatus` | choice, read-only | Whether it's loading, ready, or at its end. One of `MediaPlayer.NoMedia`, `MediaPlayer.LoadingMedia`, `MediaPlayer.LoadedMedia`, `MediaPlayer.StalledMedia`, `MediaPlayer.BufferingMedia`, `MediaPlayer.BufferedMedia`, `MediaPlayer.EndOfMedia`, `MediaPlayer.InvalidMedia`. |
| `position` | int | Where it is, in milliseconds. |
| `duration` | int, read-only | How long it is. |
| `loops` | int | How many times. |
| `playbackRate` | real | How fast, 1 being normal. |
| `seekable` | bool, read-only | Whether one can go to another place. |
| `hasAudio` | bool, read-only | Whether there's sound in it. |
| `hasVideo` | bool, read-only | Whether there's a picture in it. |
| `metaData` | MediaMetaData | Title, artist and so on. |
| `error` | choice, read-only | What went wrong. One of `MediaPlayer.NoError`, `MediaPlayer.ResourceError`, `MediaPlayer.FormatError`, `MediaPlayer.NetworkError`, `MediaPlayer.AccessDeniedError`. |
| `errorString` | string, read-only | The same in words. |
| `onErrorOccurred` | signal (error, errorString) | Something went wrong. |
| `play()` | function | Plays. |
| `pause()` | function | Holds it. |
| `stop()` | function | Stops it. |

*Also there:* `activeAudioTrack`, `activeSubtitleTrack`, `activeVideoTrack`, `audioBufferOutput`, `audioTracks`, `bufferProgress`, `pitchCompensation`, `pitchCompensationAvailability`, `playbackOptions`, `subtitleTracks`, `videoTracks`, `resetPlaybackOptions()`.

```qml
MediaPlayer {
    id: player // player.play()
    source: "" // a file beside this one, or an address
    audioOutput: AudioOutput { volume: 0.8 }
}
```

## AudioOutput

Where the sound goes, and how loud.

`import QtMultimedia` · [Qt's page](https://doc.qt.io/qt-6/qml-qtmultimedia-audiooutput.html)

| Name | Kind | What it is |
|---|---|---|
| `volume` | real | From 0 to 1. |
| `muted` | bool | Whether it's silent. |
| `device` | AudioDevice | Which speaker or headphones. |

```qml
MediaPlayer {
    id: player // player.play()
    source: "" // a file beside this one, or an address
    audioOutput: AudioOutput { volume: 0.8 }
}
```

## VideoOutput

Shows the picture of a `MediaPlayer` or a camera.

`import QtMultimedia` · has all that [`Item`](items.md#item) has · [Qt's page](https://doc.qt.io/qt-6/qml-qtmultimedia-videooutput.html)

| Name | Kind | What it is |
|---|---|---|
| `fillMode` | choice | What to do when it has other proportions. One of `VideoOutput.Stretch`, `VideoOutput.PreserveAspectFit`, `VideoOutput.PreserveAspectCrop`. |
| `orientation` | int | By how many degrees it's turned. |
| `mirrored` | bool | Whether it's shown from right to left. |
| `sourceRect` | rect, read-only | Which part of the picture shows. |
| `contentRect` | rect, read-only | Where in the item the picture is. |
| `clearOutput()` | function | Makes it empty. |

*Also there:* `endOfStreamPolicy`, `videoSink`, `videoSink()`.

## SoundEffect

A short sound without delay, from a WAV file.

`import QtMultimedia` · [Qt's page](https://doc.qt.io/qt-6/qml-qtmultimedia-soundeffect.html)

| Name | Kind | What it is |
|---|---|---|
| `source` | url | The file. |
| `volume` | real | From 0 to 1. |
| `muted` | bool | Whether it's silent. |
| `loops` | int | How many times. |
| `playing` | bool, read-only | Whether it plays. |
| `status` | choice, read-only | Whether it's loaded. One of `SoundEffect.Null`, `SoundEffect.Loading`, `SoundEffect.Ready`, `SoundEffect.Error`. |
| `play()` | function | Plays it. |
| `stop()` | function | Stops it. |

*Also there:* `audioDevice`, `loopsRemaining`.

```qml
SoundEffect {
    id: click // click.play()
    source: "" // a .wav file beside this one
}
```

## CaptureSession

Joins a camera, a microphone, a picture and a recorder.

`import QtMultimedia` · [Qt's page](https://doc.qt.io/qt-6/qml-qtmultimedia-capturesession.html)

| Name | Kind | What it is |
|---|---|---|
| `camera` | Camera | The `Camera`. |
| `audioInput` | AudioInput | The microphone, an `AudioInput`. |
| `videoOutput` | QtObject | Where the picture shows. |
| `imageCapture` | ImageCapture | For photos. |
| `recorder` | MediaRecorder | For films. |
| `screenCapture` | ScreenCapture | The screen instead of a camera. |
| `windowCapture` | WindowCapture | Another window instead. |

*Also there:* `audioBufferInput`, `audioOutput`, `nativeVideoSource`, `videoFrameInput`.

## Camera

A camera. An app has to ask for it first, with [`CameraPermission`](logic.md#camerapermission). On a Mac, Facet's preview doesn't get it.

`import QtMultimedia` · [Qt's page](https://doc.qt.io/qt-6/qml-qtmultimedia-camera.html)

| Name | Kind | What it is |
|---|---|---|
| `active` | bool | Whether it's on. |
| `cameraDevice` | CameraDevice | Which one, from `MediaDevices`. |
| `zoomFactor` | real | How close. |
| `flashMode` | choice | Whether it flashes. One of `Camera.FlashOff`, `Camera.FlashOn`, `Camera.FlashAuto`. |
| `torchMode` | choice | Whether its light is on. One of `Camera.TorchOff`, `Camera.TorchOn`, `Camera.TorchAuto`. |
| `focusMode` | choice | How it finds the focus. One of `Camera.FocusModeAuto`, `Camera.FocusModeAutoNear`, `Camera.FocusModeAutoFar`, `Camera.FocusModeHyperfocal`, `Camera.FocusModeInfinity`, `Camera.FocusModeManual`. |
| `onErrorOccurred` | signal (error, errorString) | Something went wrong. |
| `start()` | function | Switches it on. |
| `stop()` | function | Switches it off. |

*Also there:* `cameraFormat`, `colorTemperature`, `customFocusPoint`, `error`, `errorString`, `exposureCompensation`, `exposureMode`, `exposureTime`, `flashReady`, `focusDistance`, `focusPoint`, `isoSensitivity`, `manualExposureTime`, `manualIsoSensitivity`, `maximumZoomFactor`, `minimumZoomFactor`, `supportedFeatures`, `whiteBalanceMode`, `onFlashReady`, `isExposureModeSupported()`, `isFlashModeSupported()`, `isFlashReady()`, `isFocusModeSupported()`, `isTorchModeSupported()`, `isWhiteBalanceModeSupported()`, `zoomTo()`.

## ImageCapture

Takes photos in a `CaptureSession`.

`import QtMultimedia` · [Qt's page](https://doc.qt.io/qt-6/qml-qtmultimedia-imagecapture.html)

| Name | Kind | What it is |
|---|---|---|
| `preview` | string, read-only | The last one, for an `Image`. |
| `readyForCapture` | bool, read-only | Whether it can take one now. |
| `metaData` | MediaMetaData | Title, artist and so on. |
| `error` | choice, read-only | What went wrong. One of `ImageCapture.NoError`, `ImageCapture.NotReadyError`, `ImageCapture.ResourceError`, `ImageCapture.OutOfSpaceError`, `ImageCapture.NotSupportedFeatureError`, `ImageCapture.FormatError`. |
| `errorString` | string, read-only | The same in words. |
| `onImageCaptured` | signal (id, preview) | One was taken. |
| `onImageSaved` | signal (id, fileName) | It's in its file. |
| `onErrorOccurred` | signal (id, error, errorString) | Something went wrong. |
| `capture()` | function | Takes one. |
| `captureToFile(location)` | function | Takes one into a file. |

*Also there:* `saveToFile()`, `fileFormat`, `quality`, `supportedFormats`, `onImageAvailable`, `onImageMetadataAvailable`.

## MediaRecorder

Records in a `CaptureSession`.

`import QtMultimedia` · [Qt's page](https://doc.qt.io/qt-6/qml-qtmultimedia-mediarecorder.html)

| Name | Kind | What it is |
|---|---|---|
| `outputLocation` | url | Which file. |
| `recorderState` | choice, read-only | Recording, paused or stopped. One of `MediaRecorder.StoppedState`, `MediaRecorder.RecordingState`, `MediaRecorder.PausedState`. |
| `duration` | int, read-only | How long it is by now. |
| `quality` | choice | How good. One of `MediaRecorder.VeryLowQuality`, `MediaRecorder.LowQuality`, `MediaRecorder.NormalQuality`, `MediaRecorder.HighQuality`, `MediaRecorder.VeryHighQuality`. |
| `mediaFormat` | MediaFormat | In which format. |
| `metaData` | MediaMetaData | Title, artist and so on. |
| `error` | choice, read-only | What went wrong. One of `MediaRecorder.NoError`, `MediaRecorder.ResourceError`, `MediaRecorder.FormatError`, `MediaRecorder.OutOfSpaceError`, `MediaRecorder.LocationNotWritable`. |
| `errorString` | string, read-only | The same in words. |
| `onErrorOccurred` | signal (error, errorString) | Something went wrong. |
| `record()` | function | Begins. |
| `pause()` | function | Holds it. |
| `stop()` | function | Ends it. |

*Also there:* `actualLocation`, `audioBitRate`, `audioChannelCount`, `audioSampleRate`, `autoStop`, `encodingMode`, `videoBitRate`, `videoFrameRate`, `videoResolution`.

## MediaDevices

The cameras, microphones and speakers there are.

`import QtMultimedia` · [Qt's page](https://doc.qt.io/qt-6/qml-qtmultimedia-mediadevices.html)

| Name | Kind | What it is |
|---|---|---|
| `audioInputs` | list of AudioDevice | The microphones. |
| `audioOutputs` | list of AudioDevice | The speakers and headphones. |
| `videoInputs` | list of CameraDevice | The cameras. |
| `defaultAudioInput` | AudioDevice | The microphone the system prefers. |
| `defaultAudioOutput` | AudioDevice | The speaker it prefers. |
| `defaultVideoInput` | CameraDevice | The camera it prefers. |

## AudioInput

A microphone.

`import QtMultimedia` · [Qt's page](https://doc.qt.io/qt-6/qml-qtmultimedia-audioinput.html)

| Name | Kind | What it is |
|---|---|---|
| `device` | AudioDevice | Which one. |
| `volume` | real | From 0 to 1. |
| `muted` | bool | Whether it's silent. |

## ScreenCapture

The screen as a source for a `CaptureSession`.

`import QtMultimedia` · [Qt's page](https://doc.qt.io/qt-6/qml-qtmultimedia-screencapture.html)

| Name | Kind | What it is |
|---|---|---|
| `screen` | ScreenInfo | Which one. |
| `active` | bool | Whether it's on. |
| `onErrorOccurred` | signal (error, errorString) | Something went wrong. |
| `start()` | function | Switches it on. |
| `stop()` | function | Switches it off. |

*Also there:* `maximumFrameRate`, `error`, `errorString`.

## WindowCapture

A window as a source.

`import QtMultimedia` · [Qt's page](https://doc.qt.io/qt-6/qml-qtmultimedia-windowcapture.html)

| Name | Kind | What it is |
|---|---|---|
| `window` | CapturableWindow | Which one. |
| `active` | bool | Whether it's on. |
| `onErrorOccurred` | signal (error, errorString) | Something went wrong. |
| `capturableWindows()` | function | Those there are. |
| `start()` | function | Switches it on. |
| `stop()` | function | Switches it off. |

*Also there:* `maximumFrameRate`, `error`, `errorString`.

## MediaMetaData

Title, artist and other things about a file.

`import QtMultimedia`

| Name | Kind | What it is |
|---|---|---|
| `value(k)` | function | What it says for a key: `value(MediaMetaData.Title)`. |
| `stringValue(k)` | function | The same as a text. |
| `keys()` | function | What there is. |

*Also there:* `clear()`, `insert()`, `isEmpty()`, `remove()`.

## MediaFormat

A file format with its codecs.

`import QtMultimedia`

| Name | Kind | What it is |
|---|---|---|
| `fileFormat` | choice | The format. |
| `audioCodec` | choice | For the sound. One of `MediaFormat.Unspecified`, `MediaFormat.MP3`, `MediaFormat.AAC`, `MediaFormat.AC3`, `MediaFormat.EAC3`, `MediaFormat.FLAC`, `MediaFormat.DolbyTrueHD`, `MediaFormat.Opus`, `MediaFormat.Vorbis`, `MediaFormat.Wave`, `MediaFormat.WMA`, `MediaFormat.ALAC`, `MediaFormat.LastAudioCodec`. |
| `videoCodec` | choice | For the picture. One of `MediaFormat.Unspecified`, `MediaFormat.MPEG1`, `MediaFormat.MPEG2`, `MediaFormat.MPEG4`, `MediaFormat.H264`, `MediaFormat.H265`, `MediaFormat.VP8`, `MediaFormat.VP9`, `MediaFormat.AV1`, `MediaFormat.Theora`, `MediaFormat.WMV`, `MediaFormat.MotionJPEG`, `MediaFormat.LastVideoCodec`. |

*Also there:* `audioCodecDescription()`, `audioCodecName()`, `fileFormatDescription()`, `fileFormatName()`, `isSupported()`, `supportedAudioCodecs()`, `supportedFileFormats()`, `supportedVideoCodecs()`, `videoCodecDescription()`, `videoCodecName()`.

## AudioDevice

A microphone or a speaker.

`import QtMultimedia`

| Name | Kind | What it is |
|---|---|---|
| `description` | string, read-only | Its name. |
| `id` | ByteArray | How the system knows it. |
| `isDefault` | bool, read-only | Whether the system prefers it. |

*Also there:* `mode`.

## CameraDevice

A camera.

`import QtMultimedia`

| Name | Kind | What it is |
|---|---|---|
| `description` | string, read-only | Its name. |
| `position` | choice, read-only | At the front or the back. One of `CameraDevice.UnspecifiedPosition`, `CameraDevice.BackFace`, `CameraDevice.FrontFace`. |
| `isDefault` | bool, read-only | Whether the system prefers it. |

*Also there:* `correctionAngle`, `id`, `videoFormats`.

## PlaybackOptions

Finer settings of a `MediaPlayer`.

`import QtMultimedia` · [Qt's page](https://doc.qt.io/qt-6/qml-qtmultimedia-playbackoptions.html)

| Name | Kind | What it is |
|---|---|---|
| `networkTimeout` | milliseconds | How long it waits for the network. |
| `playbackIntent` | choice | Whether it should be smooth or without delay. One of `PlaybackOptions.Playback`, `PlaybackOptions.LowLatencyStreaming`. |

*Also there:* `probeSize`, `networkTimeoutMs`.

## VideoSink

The place in a `VideoOutput` where pictures arrive.

`import QtMultimedia`

| Name | Kind | What it is |
|---|---|---|
| `videoSize` | size, read-only | How large they are. |
| `subtitleText` | string | The subtitle that belongs to it. |
