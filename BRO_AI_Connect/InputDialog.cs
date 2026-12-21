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

    // 0.4.1: Meldung wie MessageBox, aber etwas groesser und mit groesserer Schrift
    public static DialogResult Message(string text, string caption, MessageBoxButtons buttons = MessageBoxButtons.OK,
                                       MessageBoxIcon icon = MessageBoxIcon.None)
    {
        using var f = new Form
        {
            Text = caption, FormBorderStyle = FormBorderStyle.FixedDialog, StartPosition = FormStartPosition.CenterScreen,
            MinimizeBox = false, MaximizeBox = false, TopMost = true, ShowInTaskbar = false,
            Font = new Font("Segoe UI", 10.5f), AutoScaleMode = AutoScaleMode.Dpi, AutoScaleDimensions = new SizeF(96f, 96f),
        };
        Icon sys = icon switch
        {
            MessageBoxIcon.Information => SystemIcons.Information,
            MessageBoxIcon.Question => SystemIcons.Question,
            MessageBoxIcon.Warning => SystemIcons.Warning,
            MessageBoxIcon.Error => SystemIcons.Error,
            _ => null,
        };
        int left = 24;
        if (sys != null)
        {
            f.Controls.Add(new PictureBox { Image = sys.ToBitmap(), Left = 22, Top = 26, Width = 32, Height = 32, SizeMode = PictureBoxSizeMode.CenterImage });
            left = 72;
        }
        const int width = 460;
        var label = new Label { Text = text, Left = left, Top = 24, AutoSize = true, MaximumSize = new Size(width - left - 24, 0) };
        f.Controls.Add(label);
        int y = Math.Max(24 + label.PreferredHeight, 120) + 24;

        Button Btn(string s, DialogResult r, int x) => new Button { Text = s, Left = x, Top = y, Width = 110, Height = 34, DialogResult = r };
        if (buttons == MessageBoxButtons.YesNo)
        {
            var yes = Btn("Ja", DialogResult.Yes, width - 24 - 110 - 10 - 110);
            var no = Btn("Nein", DialogResult.No, width - 24 - 110);
            f.Controls.AddRange(new Control[] { yes, no });
            f.AcceptButton = yes;
            f.CancelButton = no;
        }
        else
        {
            var ok = Btn("OK", DialogResult.OK, width - 24 - 110);
            f.Controls.Add(ok);
            f.AcceptButton = ok;
            f.CancelButton = ok;
        }
        f.ClientSize = new Size(width, y + 34 + 18);
        var res = f.ShowDialog();
        return res == DialogResult.Cancel && buttons == MessageBoxButtons.YesNo ? DialogResult.No : res;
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
