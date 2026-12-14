using System;

namespace Godot
{
    [AttributeUsage(AttributeTargets.Field | AttributeTargets.Property)]
    public class ExportAttribute : Attribute
    {
        private PropertyHint hint;
        private string hintString;
        private string tooltip;

        public ExportAttribute(PropertyHint hint = PropertyHint.None, string hintString = "", string tooltip = "")
        {
            this.hint = hint;
            this.hintString = hintString;
            this.tooltip = tooltip;
        }
    }

    [AttributeUsage(AttributeTargets.Field | AttributeTargets.Property)]
    public class ExportTooltipAttribute : Attribute
    {
        private string tooltip;

        public ExportTooltipAttribute(string tooltip)
        {
            this.tooltip = tooltip;
        }
    }

    [AttributeUsage(AttributeTargets.Field | AttributeTargets.Property)]
    public class ExportCategoryAttribute : Attribute
    {
        private string name;

        public ExportCategoryAttribute(string name = "")
        {
            this.name = name;
        }
    }

    [AttributeUsage(AttributeTargets.Field | AttributeTargets.Property)]
    public class ExportGroupAttribute : Attribute
    {
        private string name;
        private string prefix;

        public ExportGroupAttribute(string name, string prefix = "")
        {
            this.name = name;
            this.prefix = prefix;
        }
    }
}
