using System;
using System.Collections.Generic;
using System.ComponentModel;
using System.Data;
using System.Drawing;
using System.Linq;
using System.Text;
using System.Threading.Tasks;
using System.Windows.Forms;
using System.IO;
using System.Runtime.InteropServices;

namespace Fudimo_PVZModLoader_Runner
{
    public partial class Form1 : Form
    {
        [DllImport("RunGameAndInjectDll.dll")]
        public static extern bool RunGameAndInjectDll();


        public Form1()
        {
            InitializeComponent();
        }

        SortedSet<string> gDisableMods = new SortedSet<string>();

        private void Form1_Load(object sender, EventArgs e)
        {
            if (!File.Exists(Directory.GetCurrentDirectory() + "\\Fudimo_PVZModLoader_DisableMods.txt"))
            {
                File.Create(Directory.GetCurrentDirectory() + "\\Fudimo_PVZModLoader_DisableMods.txt").Close();
            }
            StreamReader aDisableModsFile = new StreamReader(Directory.GetCurrentDirectory() + "\\Fudimo_PVZModLoader_DisableMods.txt", Encoding.GetEncoding("GBK"));
            while(!aDisableModsFile.EndOfStream) 
            {
                gDisableMods.Add(aDisableModsFile.ReadLine());
            }
            foreach (string directory in Directory.EnumerateDirectories(Directory.GetCurrentDirectory() + "\\mods\\"))
            {
                string aModName = directory.Substring(directory.LastIndexOf("\\") + 1);
                mModList.Items.Add(aModName);
            }
            aDisableModsFile.Close();
            mModList.Refresh();
        }

        private void button2_Click(object sender, EventArgs e)
        {
            if (mModList.SelectedItem == null)
                return;
            if (gDisableMods.Contains(mModList.SelectedItem.ToString()))
            {
                gDisableMods.Remove(mModList.SelectedItem.ToString());
            }
            else
            {
                gDisableMods.Add(mModList.SelectedItem.ToString());
            }
            StreamWriter aDisableModsFile = new StreamWriter(Directory.GetCurrentDirectory() + "\\Fudimo_PVZModLoader_DisableMods.txt", false, Encoding.GetEncoding("GBK"));
            foreach (string aModName in gDisableMods)
            {
                aDisableModsFile.WriteLine(aModName);
            }
            aDisableModsFile.Close();
            mModList.Refresh();
        }

        private void mModList_DrawItem(object sender, DrawItemEventArgs e)
        {
            if (e.Index < 0) return;

            // 获取当前要绘制的项
            string itemText = mModList.Items[e.Index].ToString();

            // --- 核心逻辑：根据条件决定颜色 ---
            Brush textBrush = Brushes.Black; // 默认颜色

            if (gDisableMods.Contains(itemText))
            {
                textBrush = Brushes.Gray;
            }

            // 开始绘制
            // 1. 绘制背景 (如果不绘制，背景可能是透明的)
            e.DrawBackground();

            // 2. 使用计算出的颜色绘制文本
            // 使用 e.Graphics 对象进行绘制

            e.DrawFocusRectangle();
            e.Graphics.DrawString(itemText, e.Font, textBrush, e.Bounds);
        }

        private void button1_Click(object sender, EventArgs e)
        {
            if(RunGameAndInjectDll())
            {
                this.Close();
            }
            else
            {
                MessageBox.Show("游戏启动失败！", "错误！", MessageBoxButtons.OK, MessageBoxIcon.Error);
            }
        }
    }
}
