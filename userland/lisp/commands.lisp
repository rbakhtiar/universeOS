
(defpackage :universe-shell
  (:use :cl)
  (:export :start-shell :register-command))

(in-package :universe-shell)

(defparameter *command-table*
  (make-hash-table :test #'equalp))

(defun register-command (name function)
  (unless (and
           (stringp name)
           (functionp function))
    (error "Invalid command registration."))

  (setf (gethash name *command-table*) function))

(defun command-help ()
  (format t "~%UNIVERSE SHELL~%")

  (maphash
    (lambda (name function)
      (declare (ignore function))
      (format t "  ~a~%" name))
    *command-table*))

(defun command-about ()
  (format t "~%universeOS Genesis 0.1.0~%")
  (format t "64-bit operating system~%")
  (format t "Architecture: x86_64~%"))

(defun command-version ()
  (format t "universeOS 0.1.0~%"))

(register-command "help" #'command-help)
(register-command "about" #'command-about)
(register-command "version" #'command-version)

(defun execute-command (input)
  (let ((command (gethash input *command-table*)))
    (if command
        (funcall command)
        (format t "Unknown command: ~a~%" input))))

(defun start-shell ()
  (format t "UNIVERSE SHELL~%")
  (format t "Type help for commands.~%")

  (loop
    (format t "universe> ")
    (finish-output)

    (let ((input (read-line *standard-input* nil nil)))
      (unless input
        (return))

      (execute-command input))))
