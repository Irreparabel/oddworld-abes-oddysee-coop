# Koop-Launcher: Fenster zum Hosten oder Beitreten, im Stil des Hauptmenues. Setzt nur die Startschalter von relive.exe.
# Oberflaeche und Logik stehen in launcher\CoopLauncher.cs und werden hier beim Start uebersetzt.
Add-Type -AssemblyName System.Windows.Forms
$here = Split-Path -Parent $MyInvocation.MyCommand.Path
try {
    $source = Join-Path $here 'launcher\CoopLauncher.cs'
    if (-not (Test-Path -LiteralPath $source)) { throw 'The "launcher" folder is missing. Please unzip all files into the game folder.' }
    $code = [System.IO.File]::ReadAllText($source, [System.Text.Encoding]::UTF8)
    Add-Type -TypeDefinition $code -ReferencedAssemblies System.Windows.Forms, System.Drawing, System.Web.Extensions
    [CoopLauncher.MainForm]::Run($here)
} catch {
    [void][System.Windows.Forms.MessageBox]::Show("The launcher could not start:`n$($_.Exception.Message)", 'Oddworld Co-op')
}
