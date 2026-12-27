# Launch KDE Plasma Wayland automatically on tty1 (mirrors ~/.bash_profile)
export PATH="$HOME/.local/bin:$PATH"

if [ -z "$WAYLAND_DISPLAY" ] && [ "$(tty 2>/dev/null)" = "/dev/tty1" ]; then
  exec /usr/local/bin/start-tablet-plasma
fi
