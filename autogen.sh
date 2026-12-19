set -e

# Run from the directory where autogen.sh lives
srcdir=$(dirname "$0")
test -z "$srcdir" && srcdir=.

(
  cd "$srcdir"
  mkdir -p m4
  autoreconf --install --force --verbose
)
