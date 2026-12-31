require "tmpdir"
require "fileutils"
require "json"
require "open3"
require "rbconfig"

root = File.expand_path("../..", __dir__)
manifest_script = File.join(root, "tools/release/manifest.rb")
verify_script = File.join(root, "tools/release/verify.rb")

def run_ruby(script, *args, chdir:)
  Open3.capture3(RbConfig.ruby, script, *args, chdir: chdir)
end

Dir.mktmpdir("universeos-release-test-") do |tmp|
  release_dir = File.join(tmp, "dist")
  FileUtils.mkdir_p(release_dir)
  iso = File.join(release_dir, "UniverseOS.iso")
  File.binwrite(iso, "UniverseOS test image\n" * 128)

  stdout, stderr, status = run_ruby(manifest_script, iso, chdir: tmp)
  abort "Manifest generation failed:\n#{stdout}\n#{stderr}" unless status.success?

  manifest = File.join(tmp, "dist", "UniverseOS.manifest.json")
  stdout, stderr, status = run_ruby(verify_script, manifest, chdir: tmp)
  abort "Valid release was rejected:\n#{stdout}\n#{stderr}" unless status.success?

  original = File.binread(iso)
  File.binwrite(iso, original + "tamper")
  _stdout, _stderr, status = run_ruby(verify_script, manifest, chdir: tmp)
  abort "Size-mismatched artifact was accepted." if status.success?

  File.binwrite(iso, original)
  changed = original.dup
  changed.setbyte(0, changed.getbyte(0) ^ 0x01)
  File.binwrite(iso, changed)
  _stdout, _stderr, status = run_ruby(verify_script, manifest, chdir: tmp)
  abort "Same-size SHA-256 mismatch was accepted." if status.success?

  malicious = JSON.parse(File.read(manifest))
  malicious["artifact"] = "../outside.iso"
  File.write(manifest, JSON.pretty_generate(malicious))
  _stdout, _stderr, status = run_ruby(verify_script, manifest, chdir: tmp)
  abort "Path traversal artifact was accepted." if status.success?

  malicious["artifact"] = "UniverseOS.iso"
  malicious["sha256"] = "not-a-digest"
  File.write(manifest, JSON.pretty_generate(malicious))
  _stdout, _stderr, status = run_ruby(verify_script, manifest, chdir: tmp)
  abort "Malformed digest was accepted." if status.success?
end

puts "UNIVERSEOS RELEASE TESTS PASSED"
puts "- valid manifest accepted"
puts "- size-mismatched artifact rejected\n- same-size SHA-256 mismatch rejected"
puts "- path traversal rejected"
puts "- malformed SHA-256 rejected"
