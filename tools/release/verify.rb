
require "json"
require "digest"

manifest_path = ARGV.fetch(
  0,
  "dist/UniverseOS.manifest.json"
)

abort "Manifest not found." unless File.file?(manifest_path)

manifest = JSON.parse(File.read(manifest_path))

required = %w[
  operating_system
  version
  architecture
  artifact
  size_bytes
  sha256
]

missing = required.reject {
  |key| manifest.key?(key)
}

abort "Missing fields: #{missing.join(', ')}" unless missing.empty?

abort "Wrong operating system." unless
  manifest["operating_system"] == "universeOS"

abort "Unsupported architecture." unless
  manifest["architecture"] == "x86_64"

artifact_name = manifest["artifact"]
abort "Invalid artifact name." unless
  artifact_name.is_a?(String) &&
  !artifact_name.empty? &&
  File.basename(artifact_name) == artifact_name &&
  !artifact_name.include?("\\\\")

expected_hash = manifest["sha256"]
abort "Invalid SHA-256 value." unless
  expected_hash.is_a?(String) &&
  expected_hash.match?(/\\A[0-9a-f]{64}\\z/i)

artifact = File.join(
  File.dirname(manifest_path),
  artifact_name
)

abort "Artifact missing." unless File.file?(artifact)

actual_size = File.size(artifact)

abort "Size mismatch." unless
  actual_size == manifest["size_bytes"]

actual_hash = Digest::SHA256.file(artifact).hexdigest

abort "SHA-256 mismatch." unless
  actual_hash == expected_hash.downcase

puts "UNIVERSEOS RELEASE VERIFIED"
puts "Version: #{manifest['version']}"
puts "Architecture: #{manifest['architecture']}"
puts "Artifact: #{artifact}"
puts "Integrity: VALID"
