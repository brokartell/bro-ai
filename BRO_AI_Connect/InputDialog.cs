namespace BroAiConnect;

// kleines Eingabefenster (Windows Forms hat keins eingebaut)
static class InputDialog
{
    // gibt null zurueck, wenn abgebrochen
    public static string Ask(string title, string prompt, string value, int maxLength)
    {
        using var f = new Form
        {
            Text = title, FormBorderStyle = FormBorderStyle.FixedDialog, StartPosition = FormStartPosition.CenterScreen,
            MinimizeBox = false, MaximizeBox = false, TopMost = true,
            Font = new Font("Segoe UI", 10f), AutoScaleMode = AutoScaleMode.Dpi, AutoScaleDimensions = new SizeF(96f, 96f),
        };
        // Text bricht automatisch um, das Fenster waechst mit (auch bei grosser Windows-Schrift)
        var label = new Label { Text = prompt, Left = 12, Top = 10, AutoSize = true, MaximumSize = new Size(396, 0) };
        f.Controls.Add(label);
        int y = 10 + label.PreferredHeight + 10;
        var box = new TextBox { Text = value, Left = 12, Top = y, Width = 396, MaxLength = maxLength };
        y += box.PreferredHeight + 16;
        var ok = new Button { Text = "OK", Left = 186, Top = y, Width = 100, Height = 32, DialogResult = DialogResult.OK };
        var cancel = new Button { Text = "Abbrechen", Left = 296, Top = y, Width = 112, Height = 32, DialogResult = DialogResult.Cancel };
        f.Controls.AddRange(new Control[] { box, ok, cancel });
        f.ClientSize = new Size(420, y + 32 + 12);
        f.AcceptButton = ok;
        f.CancelButton = cancel;
        return f.ShowDialog() == DialogResult.OK ? box.Text : null;
    }

    // Auswahl aus einer Liste, -1 = abgebrochen
    public static int Choose(string title, string prompt, string[] items)
    {
        using var f = new Form
        {
            Text = title, FormBorderStyle = FormBorderStyle.FixedDialog, StartPosition = FormStartPosition.CenterScreen,
            MinimizeBox = false, MaximizeBox = false, TopMost = true,
            Font = new Font("Segoe UI", 10f), AutoScaleMode = AutoScaleMode.Dpi, AutoScaleDimensions = new SizeF(96f, 96f),
        };
        var label = new Label { Text = prompt, Left = 12, Top = 10, AutoSize = true, MaximumSize = new Size(476, 0) };
        f.Controls.Add(label);
        int y = 10 + label.PreferredHeight + 10;
        var list = new ListBox { Left = 12, Top = y, Width = 476, Height = 120 };
        list.Items.AddRange(items);
        if (items.Length > 0) list.SelectedIndex = 0;
        y += 130;
        var ok = new Button { Text = "OK", Left = 266, Top = y, Width = 100, Height = 32, DialogResult = DialogResult.OK };
        var cancel = new Button { Text = "Abbrechen", Left = 376, Top = y, Width = 112, Height = 32, DialogResult = DialogResult.Cancel };
        list.DoubleClick += (_, _) => { f.DialogResult = DialogResult.OK; f.Close(); };
        f.Controls.AddRange(new Control[] { list, ok, cancel });
        f.ClientSize = new Size(500, y + 32 + 12);
        f.AcceptButton = ok;
        f.CancelButton = cancel;
        return f.ShowDialog() == DialogResult.OK ? list.SelectedIndex : -1;
    }

    // "http://192.168.178.55/" -> "192.168.178.55"
    public static string CleanHost(string s)
    {
        s = (s ?? "").Trim();
        foreach (var p in new[] { "http://", "https://" })
            if (s.StartsWith(p, StringComparison.OrdinalIgnoreCase)) s = s[p.Length..];
        return s.TrimEnd('/').Trim();
    }
}
