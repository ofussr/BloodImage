# BloodImage 0.1.0

## Русский

Библиотека чтения изображений на Blood 0.0.28. В этой версии Blood читает фрагменты ICC-профиля из заголовка RGB JPEG и собирает их по номеру даже при ином порядке записи. Для нестандартных заголовков сохранён путь через libjpeg. Цвет преобразует Little CMS.

Выберите один архив для своей ОС. Если сомневаетесь в поддержке x86-64-v3, выбирайте x86-64. В комплекте заголовок bloodimage.h для ABI 1. В Windows оставьте DLL вместе. В Linux нужны системные кодеки.

## English

Image library for Blood 0.0.28. Blood now reads RGB JPEG ICC segments and reassembles them by sequence number, including out-of-order chunks. Unusual headers retain the libjpeg fallback. Little CMS performs the color conversion.

Choose one archive for your OS. Use x86-64 when unsure about x86-64-v3 support. Each archive includes bloodimage.h for ABI 1. Keep the Windows DLLs together. Linux uses system codecs.
