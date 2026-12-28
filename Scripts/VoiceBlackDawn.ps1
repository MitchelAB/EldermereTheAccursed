# Temporary local timing track. Run under Windows PowerShell 5.1.
$ErrorActionPreference='Stop'
Add-Type -AssemblyName System.Runtime.WindowsRuntime
$voice = [Windows.Media.SpeechSynthesis.SpeechSynthesizer,Windows.Media.SpeechSynthesis,ContentType=WindowsRuntime]::new()
$voice.Voice = [Windows.Media.SpeechSynthesis.SpeechSynthesizer]::AllVoices | Where-Object DisplayName -eq 'Microsoft George'
$asTask = [System.WindowsRuntimeSystemExtensions].GetMethods() | Where-Object { $_.Name -eq 'AsTask' -and $_.IsGenericMethod -and $_.GetParameters().Count -eq 1 -and $_.GetGenericArguments().Count -eq 1 } | Select-Object -First 1
$folder = Join-Path $PSScriptRoot '../Assets/TitleAtmosphere/George'
$lines = @(
'Fifteen years ago, in Everlight, the Black Dawn began. <break time="280ms"/> The first Accursed appeared.',
'Morning came. <break time="660ms"/> Above the rooftops rose a black sun.',
'Then sunlight returned. <break time="520ms"/> In its light lay the ruins of Caelrath.'
)
for($i=0;$i -lt $lines.Count;$i++){
    $ssml='<speak version="1.0" xmlns="http://www.w3.org/2001/10/synthesis" xml:lang="en-GB"><prosody pitch="-7%" rate="'+@('+1%','-22%','-10%')[$i]+'">'+$lines[$i]+'</prosody></speak>'
    $op=$voice.SynthesizeSsmlToStreamAsync($ssml)
    $task=$asTask.MakeGenericMethod([Windows.Media.SpeechSynthesis.SpeechSynthesisStream,Windows.Media.SpeechSynthesis,ContentType=WindowsRuntime]).Invoke($null,@($op))
    $stream=$task.GetAwaiter().GetResult()
    $inputStream=[System.IO.WindowsRuntimeStreamExtensions]::AsStreamForRead($stream)
    $file=[IO.File]::Create((Join-Path $folder "A_DawnVoice$i.wav"))
    try { $inputStream.CopyTo($file) } finally { $file.Dispose(); $inputStream.Dispose(); $stream.Dispose() }
}
$voice.Dispose()
