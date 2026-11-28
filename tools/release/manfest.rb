
require "json"
require "digest"
require "time"
require "fileutils"

iso = ARGV.fetch(0, "dist/UniverseOS.iso")

abort "ISO not found: #{iso}" unless File.file?(iso)

FileUtils.mkdir_p("dist")

manifest = {
  operating_system: "universeOS",
  version: "0.1.0",
  architecture: "x86_64",
  boot_protocol: "Limine",
  build_commit: ENV.fetch("GITHUB_SHA", "local"),
  build_time_utc: Time.now.utc.iso8601,
  artifact: File.basename(iso),
  size_bytes: File.size(iso),
  sha256: Digest::SHA256.file(iso).hexdigest
}

output = "dist/UniverseOS.manifest.json"

File.write(
  output,
  JSON.pretty_generate(manifest)
)

puts "UNIVERSEOS RELEASE GENERATED"
puts "Version:  #{manifest[:version]}"
puts "SHA-256:  #{manifest[:sha256]}"
puts "Manifest: #{output}"
