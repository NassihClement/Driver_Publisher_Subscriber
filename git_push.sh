#!/usr/bin/env bash


# Récupérer le message de commit : argument(s) ou prompt
if [ "$#" -gt 0 ]; then
  MSG="$*"
else
  read -r -p "Message de commit : " MSG
  if [ -z "$MSG" ]; then
    echo "Message vide — opération annulée."
    exit 1
  fi
fi

# Ajouter tous les changements
git add .

# Tenter le commit (gère le cas où il n'y a rien à committer)
if git commit -m "$MSG"; then
  # Récupérer la branche courante
  BRANCH=$(git rev-parse --abbrev-ref HEAD)
  echo "Commit créé. Pushing vers origin/${BRANCH}..."
  if git push origin "$BRANCH"; then
    echo "Push réussi ✔"
    exit 0
  else
    echo "Erreur lors du push."
    exit 1
  fi
else
  echo "Aucun commit créé (peut-être rien à committer)."
  exit 1
fi