Function Build-Version {
    # If we're on main, invoke semantic release to get the next version
    if (${env:GITHUB_REF} -eq "refs/heads/main" -or ${env:GITHUB_REF} -eq "refs/heads/alpha" -or ${env:GITHUB_REF} -eq "refs/heads/beta")
    {
        $semanticRelease = yarn semantic-release --dry-run 2>&1 | ForEach-Object { "$_" } | Select-String -Pattern "Release ((0|[1-9]\d*)\.(0|[1-9]\d*)\.(0|[1-9]\d*)(?:-((?:0|[1-9]\d*|\d*[a-zA-Z-][0-9a-zA-Z-]*)(?:\.(?:0|[1-9]\d*|\d*[a-zA-Z-][0-9a-zA-Z-]*))*))?(?:\+([0-9a-zA-Z-]+(?:\.[0-9a-zA-Z-]+)*))?) would be published"
        if ($semanticRelease.Matches -eq $null)
        {
            return "non-release-build"
        }
        else
        {
            return $semanticRelease.Matches.Groups[1].value;
        }
    } else
    {
        return "non-release-build"
    }
}

$buildVersion = Build-Version;
echo "Building version $buildVersion"
$versionFile = ".\\src\\utils\\update\\PluginVersion.cpp"
(Get-Content $versionFile).replace("#VERSION_STRING#", "$buildVersion") | Set-Content $versionFile
