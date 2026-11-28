require "fileutils"

ROOT = File.expand_path("..", __dir__)
MANIFEST = File.join(ROOT, "packages", "catalog.txt")

def validate_manifest
  abort "Package catalog missing!" unless File.exist?(MANIFEST)

  entries = File.readlines(MANIFEST, chomp: true)
                 .reject { |line| line.empty? || line.start_with?("#") }

  names = entries.map { |line| line.split("|", 2).first }

  abort "Duplicate package names detected!" unless names.uniq == names

  puts "Package catalog: valid (#{entries.length} packages)"
end

def prepare_build
  build_dir = File.join(ROOT, "build")
  FileUtils.mkdir_p(build_dir)
  puts "Build directory ready."
end

validate_manifest
prepare_build

puts "universeOS build preparation complete."
