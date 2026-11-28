
(defparameter *universe-version* "0.1.0")

(defun command-help ()
  (format t "~%UNIVERSEOS COMMAND SYSTEM~%")
  (format t "--------------------------~%")
  (format t "help     - Show commands~%")
  (format t "about    - System information~%")
  (format t "version  - Kernel version~%"))

(defun command-about ()
  (format t "~%UNIVERSEOS~%")
  (format t "A modular operating system.~%")
  (format t "Architecture: x86_64~%"))

(defun command-version ()
  (format t "UniverseOS ~a~%" *universe-version*))

(defparameter *commands*
  (list
    (cons "help" #'command-help)
    (cons "about" #'command-about)
    (cons "version" #'command-version)))

(defun universe-dispatch (name)
  (let ((entry
          (assoc name *commands* :test #'string-equal)))
    (if entry
        (funcall (cdr entry))
        (format t "Unknown command: ~a~%" name))))

(universe-dispatch "help")
