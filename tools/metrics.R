project_root <- normalizePath(
  file.path(dirname(commandArgs(trailingOnly = FALSE)[1]), ".."),
  mustWork = FALSE
)

if (!dir.exists(project_root)) {
  project_root <- getwd()
}

cat("\n====================================\n")
cat("       UNIVERSEOS PROJECT METRICS\n")
cat("====================================\n\n")

tracked_directories <- c(
  "kernel",
  "system",
  "desktop",
  "shell",
  "tools",
  "boot",
  "packages"
)

extensions <- c(
  "c", "cpp", "h", "hpp", "cs",
  "sh", "py", "lisp", "r", "asm"
)

all_files <- list.files(
  project_root,
  recursive = TRUE,
  full.names = TRUE,
  all.files = TRUE
)

all_files <- all_files[!file.info(all_files)$isdir]

relative_files <- substring(
  all_files,
  nchar(project_root) + 2
)

source_files <- all_files[
  tolower(tools::file_ext(all_files)) %in% extensions
]

source_extensions <- tolower(tools::file_ext(source_files))

cat("PROJECT ROOT\n")
cat(project_root, "\n\n")

cat("DIRECTORY OVERVIEW\n")
for (directory in tracked_directories) {
  directory_path <- file.path(project_root, directory)

  if (dir.exists(directory_path)) {
    count <- length(list.files(
      directory_path,
      recursive = TRUE,
      all.files = TRUE
    ))

    cat(sprintf("%-12s %d entries\n", directory, count))
  } else {
    cat(sprintf("%-12s not created\n", directory))
  }
}

cat("\nLANGUAGE DISTRIBUTION\n")

if (length(source_extensions) > 0) {
  language_counts <- sort(
    table(source_extensions),
    decreasing = TRUE
  )

  print(language_counts)

  language_data <- data.frame(
    language = names(language_counts),
    files = as.integer(language_counts)
  )

  write.csv(
    language_data,
    file.path(project_root, "language-metrics.csv"),
    row.names = FALSE
  )
} else {
  cat("No source files found.\n")
}

cat("\nSOURCE SIZE\n")

total_lines <- 0
measured_files <- 0

for (file in source_files) {
  result <- tryCatch(
    length(readLines(file, warn = FALSE)),
    error = function(e) NA_integer_
  )

  if (!is.na(result)) {
    total_lines <- total_lines + result
    measured_files <- measured_files + 1
  }
}

cat("Source files:", length(source_files), "\n")
cat("Files measured:", measured_files, "\n")
cat("Total source lines:", total_lines, "\n")

cat("\nPROJECT SUMMARY\n")
cat("Total files:", length(all_files), "\n")
cat("Source files:", length(source_files), "\n")
cat("Generated:", format(Sys.time(), "%Y-%m-%d %H:%M:%S"), "\n")

cat("\nMetrics saved to language-metrics.csv when source files exist.\n")
cat("====================================\n")
