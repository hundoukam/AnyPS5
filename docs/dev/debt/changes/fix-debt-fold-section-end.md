# TechnicalDebt

## add Functional

- A [debt fragment](../../tools/debt_fold.py) table with its own header and `| --- |` separator, added to a `###` section that already has table rows before its first sub-heading, is written after the last of those rows, so its header and separator become rows of that existing table.
- [`debt_fold.py`](../../tools/debt_fold.py) takes a line starting with `|` right above a `| --- |` separator for a table header unless the line above it starts with `|` or is a separator, and does not compare the cell counts of the two lines or look at the block they are in. So a header right under a paragraph line starting with `|` is not taken for a header, and a line is taken for one where GitHub renders it as text, because its cell count differs from the separator's or the table sits right under a list item line, or as a row, because its table goes on through a line without `|`.
- A table row that [`debt_fold.py`](../../tools/debt_fold.py) adds to a `###` section is refused in two layouts GitHub renders as one table: when the section's only table has no rows and a header without a leading `|` or indented by one to three spaces, which is not taken for a table, and when the rows under its sub-headings are in a table that goes on through a line without `|`, which is taken for two tables.
