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
            MinimizeBox = false, MaximizeBox = false, ClientSize = new Size(380, 150), TopMost = true,
            Font = new Font("Segoe UI", 10f),
        };
        var label = new Label { Text = prompt, Left = 12, Top = 10, Width = 356, Height = 46 };
        var box = new TextBox { Text = value, Left = 12, Top = 62, Width = 356, MaxLength = maxLength };
        var ok = new Button { Text = "OK", Left = 196, Top = 104, Width = 80, DialogResult = DialogResult.OK };
        var cancel = new Button { Text = "Abbrechen", Left = 288, Top = 104, Width = 80, DialogResult = DialogResult.Cancel };
        f.Controls.AddRange(new Control[] { label, box, ok, cancel });
        f.AcceptButton = ok;
        f.CancelButton = cancel;
        return f.ShowDialog() == DialogResult.OK ? box.Text : null;
    }
}
