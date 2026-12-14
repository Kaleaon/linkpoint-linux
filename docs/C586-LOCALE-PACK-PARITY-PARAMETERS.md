# C586 — Locale pack parity (Android PR #649, Linux parameters)

Android PR #649 (merge `e0ae021f`, head `212ed7bc`, 61 files
+12054/-5123) completes 10 non-English locale packs, aligns
BCP-47 tags, and adds a CI translation parity gate.

Linux expression (Qt 6 / XDG, contract-only; Qt build and
base linux `.so` proof U-66 pending):

- Catalog is 11 languages: en, es, fr, de, **it**, **pt-BR**,
  **ru**, ja, ko, **zh-CN**, ar (`LanguagePicker.h`, order,
  autonyms, pill codes and search keywords exact). Legacy
  persisted `pt`/`pt_BR`/`zh-Hans`/`zh-Hans-CN` migrate to
  `pt-BR`/`zh-CN`, never reset to English. Traditional
  Chinese (`zh-Hant`/`zh-TW`/`zh-HK`/`zh-Mo`) and `pt-PT`
  are flagged unknown rather than silently served the
  Simplified/Brazilian pack (origin primary-subtag defect).
- Pack shape: 6 catalogs (`strings`, `strings_shell`,
  `strings_world`, `strings_social`, `strings_settings`,
  `strings_commerce`), 2,747 translatable strings and 60
  plurals per non-English locale, exact key parity.
  Android `values-{ar,de,es,fr,it,ja,ko,pt-rBR,ru,zh-rCN}`
  maps to Qt `i18n/linkpoint_{tag}.ts` → `.qm` with
  underscore region (`linkpoint_pt_BR.qm`,
  `linkpoint_zh_CN.qm`), bundled under XDG data, no split
  download; `QTranslator` + `QLocale::setDefault`, live
  retranslate of open windows, AT-SPI radio picker.
- CLDR cardinal quantities exact per locale: it
  one/many/other, ru one/few/many/other, ar
  zero/one/two/few/many/other, ja/ko/zh-CN other, es/fr/
  pt-BR one/many/other, en/de one/other.
- Parity gate (`LocalePackParity.h`): placeholder multiset
  exact (`%1$s`/`%2$d`, `%%` literal, Qt `%1` by index),
  duplicate/empty/extra/missing keys and quantities fail,
  and anti-English-passthrough fails unless an audited
  allowlist covers the key (`[global]` brand/format tokens
  or `[values-xx]`/`[tag]` cognates, `key` or
  `key:quantity`). Unknown allowlist sections and rotted
  entries naming no English key are errors; all violations
  are reported, never first-error-only.

Catch-up, not faked: Linux still ships only
`i18n/linkpoint_{en,fr,ja}.ts`. Importing the 10 completed
packs as Qt `.ts`/`.qm`, wiring the gate into CI over the
real files, and Qt6/`.so` proof (U-66) remain owed.
