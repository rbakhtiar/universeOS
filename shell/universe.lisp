(defparameter *os-name* "universeOS")
(defparameter *os-version* "0.1.0")
(defparameter *os-architecture* "x86_64")
(defparameter *running* t)

(defparameter *commands*
  '("help" "about" "version" "clear"
    "status" "memory" "processes"
    "desktop" "shutdown" "exit"))

(defun print-line (text)
  (format t "~a~%" text))

(defun command-help ()
  (print-line "")
  (print-line "UNIVERSEOS COMMAND INTERPRETER")
  (print-line "-----------------------------")
  (dolist (command *commands*)
    (format t "  ~a~%" command))
  (print-line ""))

(defun command-about ()
  (print-line "universeOS is an independent operating-system project.")
  (print-line "Architecture: x86-64")
  (print-line "Kernel design: Hybrid")
  (print-line "Interface: Desktop + Terminal")
  (print-line "Bootloader: Limine"))

(defun command-version ()
  (format t "~a ~a (~a)~%"
          *os-name* *os-version* *os-architecture*))

(defun command-status ()
  (print-line "SYSTEM STATUS")
  (print-line "-------------")
  (print-line "Kernel: Development")
  (print-line "Memory manager: Foundation")
  (print-line "Process manager: Foundation")
  (print-line "IPC: Foundation")
  (print-line "Desktop: Development"))

(defun command-memory ()
  (print-line "MEMORY INFORMATION")
  (print-line "Physical memory manager: bitmap allocator")
  (print-line "Page size: 4096 bytes")
  (print-line "Live hardware statistics: not connected"))

(defun command-processes ()
  (print-line "PROCESS MANAGER")
  (print-line "Process registry is implemented as a kernel module.")
  (print-line "Live process listing requires kernel integration."))

(defun command-desktop ()
  (print-line "UNIVERSE DESKTOP")
  (print-line "Theme: Emerald")
  (print-line "Window manager: Planned")
  (print-line "Desktop services: Development"))

(defun command-clear ()
  (format t "~c[2J~c[H" #\Escape #\Escape))

(defun execute-command (command)
  (cond
    ((string= command "help") (command-help))
    ((string= command "about") (command-about))
    ((string= command "version") (command-version))
    ((string= command "status") (command-status))
    ((string= command "memory") (command-memory))
    ((string= command "processes") (command-processes))
    ((string= command "desktop") (command-desktop))
    ((string= command "clear") (command-clear))
    ((string= command "exit") (setf *running* nil))
    ((string= command "shutdown")
     (print-line "This interpreter cannot shut down the host computer.")
     (print-line "Use exit to close the interpreter."))
    ((string= command "")
     nil)
    (t
     (format t "Unknown command: ~a~%" command)
     (print-line "Type help for available commands."))))

(defun universe-shell ()
  (format t "~%~a ~a~%" *os-name* *os-version*)
  (print-line "Lisp development shell. Type help.")
  (loop while *running* do
    (format t "~%universe> ")
    (finish-output)
    (let ((line (read-line *standard-input* nil nil)))
      (if line
          (execute-command
            (string-downcase (string-trim '(#\Space #\Tab) line)))
          (setf *running* nil))))
  (print-line "Interpreter closed."))

(universe-shell)
