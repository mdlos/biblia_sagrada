# Declara as páginas de ajuda padrão (Idioma C - Inglês)
help_sources = [
  'index.page',
  'introduction.page',
  'audiobook.page',
  'import_export.page',
  'version_select.page',
]

# Lista todas as mídias da pasta padrão (C/screenshots se houvesse, ou da raiz docs)
# Como suas imagens estão na raiz de docs/, passamos o caminho relativo a partir de docs/C
help_media = [
  'figures/org.temple.Bible.svg',
]

# Lista as línguas que possuem tradução das páginas (atualmente nenhuma listada além de mídias,
# mas se você criar docs/pt-BR/index.page no futuro, adicione 'pt_BR' aqui)
help_linguas = []

gnome.yelp(
  application_id,
  sources: help_sources,
  media: help_media,
  #languages: help_linguas,
  symlink_media: true # Garante que mídias comuns não sejam duplicadas no disco se houver traduções
)

#gnome.yelp(
#  application_id,
#  sources: help_files
#)
