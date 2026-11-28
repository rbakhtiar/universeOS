
(defpackage :universe-shell
  (:use :cl))

(in-package :universe-shell)

(defparameter *version* "Genesis 0.1")

(defparameter *commands*
  '("help" "about" "version" "clear" "exit"))

(defun command-help ()
  (format t "~%universeOS Commands:~%")
  (dolist (command *commands*)
    (format t "  ~a~%" command)))

(defun command-about ()
  (format t "~%universeOS")
  (format t "~%A custom x86-64 operating system.~%"))

(defun command-version ()
  (format t "~%universeOS ~a~%" *version*))

(defun command-clear ()
  (format t "~c[2J~c[H" #\Escape #\Escape))

(defun execute-command (command)
  (cond
    ((string= command "help") (command-help))
    ((string= command "about") (command-about))
    ((string= command "version") (command-version))
    ((string= command "clear") (command-clear))
    ((string= command "exit") :exit)
    (t (format t "~%Unknown command: ~a~%" command))))

(defun start-shell ()
  (format t "~%universeOS Lisp Shell~%")
  (loop
    (format t "~%universe> ")
    (finish-output)
    (let ((command (read-line *standard-input* nil nil)))
      (when (or (null command)
                (eq (execute-command command) :exit))
        (return)))))
